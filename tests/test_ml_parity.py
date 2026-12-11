import argparse
import os
import subprocess
import sys
import numpy as np
import pandas as pd
import xgboost as xgb

REPO_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(REPO_ROOT, "ml"))

from train_and_export import FEATURES, load_folder, make_model  # noqa: E402


def main():
    parser = argparse.ArgumentParser(description="Verify Python XGBoost vs exported C++ xgb_model.hpp parity.")
    parser.add_argument(
        "--exe",
        default=os.path.join(REPO_ROOT, "build", "Release", "ransom_watch_tests.exe"),
        help="Path to ransom_watch_tests.exe supporting --ml-eval",
    )
    parser.add_argument("--data-dir", default=os.path.join(REPO_ROOT, "ml", "data"))
    parser.add_argument("--model-json", default=os.path.join(REPO_ROOT, "ml", "xgb_model.json"))
    parser.add_argument("--tol", type=float, default=1e-4)
    args = parser.parse_args()

    if not os.path.exists(args.exe):
        raise FileNotFoundError(f"Test binary not found: {args.exe}")

    benign_df = load_folder(os.path.join(args.data_dir, "benign"), 0)
    ransom_df = load_folder(os.path.join(args.data_dir, "ransom"), 1)
    df = pd.concat([benign_df, ransom_df], ignore_index=True)

    # Sample rows evenly across every workload file for fast, broad parity coverage
    sample_frames = []
    for _, grp_df in df.groupby("group"):
        step = max(1, len(grp_df) // 25)
        sample_frames.append(grp_df.iloc[::step].head(25))
    sample_df = pd.concat(sample_frames, ignore_index=True)

    X_sample = sample_df[FEATURES].astype(np.float32)

    if os.path.exists(args.model_json):
        booster = xgb.Booster()
        booster.load_model(args.model_json)
        py_probs = booster.predict(xgb.DMatrix(X_sample))
    else:
        pos_all = int((df["label"] == 1).sum())
        neg_all = int((df["label"] == 0).sum())
        model = make_model(neg_all / max(1, pos_all))
        model.fit(df[FEATURES].astype(np.float32), df["label"])
        py_probs = model.predict_proba(X_sample)[:, 1]

    csv_lines = "\n".join(",".join(f"{float(v):.8g}" for v in row) for row in X_sample.values) + "\n"
    proc = subprocess.run(
        [args.exe, "--ml-eval"],
        input=csv_lines,
        text=True,
        capture_output=True,
        check=True,
    )
    cpp_probs = np.array([float(line.strip()) for line in proc.stdout.splitlines() if line.strip()], dtype=np.float64)

    if len(cpp_probs) != len(py_probs):
        raise RuntimeError(f"Row count mismatch: py={len(py_probs)} vs cpp={len(cpp_probs)}")

    max_diff = float(np.max(np.abs(py_probs - cpp_probs)))
    print(f"[ml_parity] Checked {len(py_probs)} samples across {sample_df['group'].nunique()} workloads | max_diff={max_diff:.2e}")
    if max_diff >= args.tol:
        raise AssertionError(f"Python vs C++ parity diff {max_diff:.2e} >= {args.tol:.2e}")
    print("[ml_parity] PASS")


if __name__ == "__main__":
    main()
