import argparse
import glob
import json
import math
import os
import numpy as np
import pandas as pd
import xgboost as xgb

FEATURES = [
    "writes",
    "creates",
    "renames",
    "deletes",
    "unique_files",
    "unique_dirs",
    "high_entropy_files",
    "max_entropy",
    "rename_per_write",
    "ops_per_sec",
    "high_entropy_ratio",
    "destructive_ratio",
    "write_per_file",
    "files_per_dir",
]


def add_engineered_features(df: pd.DataFrame) -> pd.DataFrame:
    df = df.copy()
    uf = df["unique_files"].clip(lower=1).astype(np.float32)
    ud = df["unique_dirs"].clip(lower=1).astype(np.float32)
    df["high_entropy_ratio"] = df["high_entropy_files"].astype(np.float32) / uf
    df["destructive_ratio"] = (df["renames"] + df["deletes"]).astype(np.float32) / uf
    df["write_per_file"] = df["writes"].astype(np.float32) / uf
    df["files_per_dir"] = df["unique_files"].astype(np.float32) / ud
    return df


def load_folder(folder: str, label: int) -> pd.DataFrame:
    frames = []
    for path in sorted(glob.glob(os.path.join(folder, "*.csv"))):
        df = pd.read_csv(path)
        if df.empty:
            continue
        if label == 1:
            # Keep only windows where actual malicious activity has started
            df = df[
                (df["high_entropy_files"] > 0)
                | (df["renames"] > 0)
                | (df["deletes"] > 0)
            ].copy()
            if df.empty:
                continue
        df = add_engineered_features(df)
        df["label"] = label
        df["group"] = os.path.basename(path)
        frames.append(df)
    if not frames:
        raise RuntimeError(f"No usable CSV rows found in {folder}")
    return pd.concat(frames, ignore_index=True)


def average_precision(y_true: np.ndarray, y_score: np.ndarray) -> float:
    positives = int((y_true == 1).sum())
    if positives == 0:
        return 0.0
    order = np.argsort(-y_score, kind="mergesort")
    y_sorted = y_true[order]
    tp = np.cumsum(y_sorted == 1)
    ranks = np.arange(1, len(y_sorted) + 1)
    precisions = tp / ranks
    return float((precisions * (y_sorted == 1)).sum() / positives)


def make_model(scale_pos_weight: float) -> xgb.XGBClassifier:
    return xgb.XGBClassifier(
        n_estimators=60,
        max_depth=4,
        learning_rate=0.08,
        subsample=0.8,
        colsample_bytree=0.6,
        colsample_bynode=0.6,
        min_child_weight=5,
        reg_lambda=5.0,
        reg_alpha=0.5,
        scale_pos_weight=scale_pos_weight,
        base_score=0.5,
        eval_metric="logloss",
        random_state=42,
    )


def eval_tree_py(node, row, feature_index):
    if "leaf" in node:
        return node["leaf"]
    idx = feature_index[node["split"]]
    cond = np.float32(node["split_condition"])
    target_id = node["yes"] if row[idx] < cond else node["no"]
    for child in node["children"]:
        if child["nodeid"] == target_id:
            return eval_tree_py(child, row, feature_index)
    raise RuntimeError("Missing child node")


def emit_node(node, feature_index, indent="    "):
    if "leaf" in node:
        return f"{indent}return {node['leaf']:.8f};\n"
    idx = feature_index[node["split"]]
    cond = float(np.float32(node["split_condition"]))
    cond_str = f"{cond:.9g}"
    if "." not in cond_str and "e" not in cond_str and "E" not in cond_str:
        cond_str += ".0"
    yes_child = next(c for c in node["children"] if c["nodeid"] == node["yes"])
    no_child = next(c for c in node["children"] if c["nodeid"] == node["no"])
    return (
        f"{indent}if (f[{idx}] < {cond_str}f) {{\n"
        f"{emit_node(yes_child, feature_index, indent + '    ')}"
        f"{indent}}} else {{\n"
        f"{emit_node(no_child, feature_index, indent + '    ')}"
        f"{indent}}}\n"
    )


def main():
    parser = argparse.ArgumentParser(description="Train XGBoost behavioral model and export C++ header.")
    parser.add_argument("--data-dir", default="ml/data", help="Directory containing benign/ and ransom/ CSV folders")
    parser.add_argument("--out", default="src/xgb_model.hpp", help="Output C++ header path")
    parser.add_argument("--json-out", default="ml/xgb_model.json", help="Output XGBoost JSON model path")
    parser.add_argument("--threshold", type=float, default=0.80, help="Validation probability threshold")
    parser.add_argument("--no-export", action="store_true", help="Run validation only without writing C++ header")
    args = parser.parse_args()

    benign_df = load_folder(os.path.join(args.data_dir, "benign"), 0)
    ransom_df = load_folder(os.path.join(args.data_dir, "ransom"), 1)
    df = pd.concat([benign_df, ransom_df], ignore_index=True)

    print(f"Loaded {len(benign_df)} benign windows across {benign_df['group'].nunique()} files")
    print(f"Loaded {len(ransom_df)} ransom windows across {ransom_df['group'].nunique()} files\n")

    print(f"=== Leave-One-Workload-Out Validation (threshold={args.threshold:.2f}) ===")
    oof_labels = []
    oof_probs = []
    for grp in sorted(df["group"].unique()):
        train_df = df[df["group"] != grp]
        val_df = df[df["group"] == grp]

        pos = int((train_df["label"] == 1).sum())
        neg = int((train_df["label"] == 0).sum())
        clf = make_model(neg / max(1, pos))
        clf.fit(train_df[FEATURES].astype(np.float32), train_df["label"])
        probs = clf.predict_proba(val_df[FEATURES].astype(np.float32))[:, 1]
        preds = (probs >= args.threshold).astype(int)
        true_label = int(val_df["label"].iloc[0])

        oof_labels.append(val_df["label"].to_numpy())
        oof_probs.append(probs)

        if true_label == 1:
            recall = preds.mean()
            print(f"  [RANSOM] {grp:24s} | windows={len(val_df):4d} | recall={recall:.3f} | max_p={probs.max():.3f}")
        else:
            fpr = preds.mean()
            print(f"  [BENIGN] {grp:24s} | windows={len(val_df):4d} | fpr={fpr:.4f}   | max_p={probs.max():.3f}")

    y_all_oof = np.concatenate(oof_labels)
    p_all_oof = np.concatenate(oof_probs)
    pr_auc = average_precision(y_all_oof, p_all_oof)
    print(f"\nOOF PR-AUC: {pr_auc:.4f}")

    pos_all = int((df["label"] == 1).sum())
    neg_all = int((df["label"] == 0).sum())
    final_model = make_model(neg_all / max(1, pos_all))
    X_all = df[FEATURES].astype(np.float32)
    final_model.fit(X_all, df["label"])

    print("\n=== Feature Importances (gain) ===")
    importances = final_model.get_booster().get_score(importance_type="gain")
    for name in sorted(FEATURES, key=lambda n: importances.get(n, 0.0), reverse=True):
        print(f"  {name:20s}: {importances.get(name, 0.0):.2f}")

    if args.no_export:
        return

    feature_index = {name: i for i, name in enumerate(FEATURES)}
    trees = [json.loads(t) for t in final_model.get_booster().get_dump(dump_format="json")]

    ref_probs = final_model.predict_proba(X_all)[:, 1]
    max_err = 0.0
    for row, ref_p in zip(X_all.values, ref_probs):
        margin = sum(eval_tree_py(t, row, feature_index) for t in trees)
        p = 1.0 / (1.0 + math.exp(-margin))
        max_err = max(max_err, abs(p - float(ref_p)))

    print(f"\nMax Python vs Exported Tree diff: {max_err:.2e}")
    assert max_err < 1e-4, "Tree export mismatch! Check base_score."

    n_feat = len(FEATURES)
    with open(args.out, "w", encoding="utf-8") as out:
        out.write("#pragma once\n#include <cmath>\n\nnamespace xgb_model {\n\n")
        out.write(f"inline constexpr int kFeatureCount = {n_feat};\n\n")
        for i, tree in enumerate(trees):
            out.write(f"inline double Tree{i}(const float f[{n_feat}]) {{\n")
            out.write(emit_node(tree, feature_index))
            out.write("}\n\n")
        out.write(f"inline double PredictProbability(const float f[{n_feat}]) {{\n")
        out.write("    double margin = 0.0;\n")
        for i in range(len(trees)):
            out.write(f"    margin += Tree{i}(f);\n")
        out.write("    return 1.0 / (1.0 + std::exp(-margin));\n")
        out.write("}\n\n} // namespace xgb_model\n")

    print(f"Wrote {args.out} ({len(trees)} trees, {n_feat} features) successfully.")
    if args.json_out:
        final_model.get_booster().save_model(args.json_out)
        print(f"Wrote {args.json_out} successfully.")


if __name__ == "__main__":
    main()
