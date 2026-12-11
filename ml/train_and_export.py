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
]

THRESHOLD = 0.80

def load_folder(folder, label):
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
        df["label"] = label
        df["group"] = os.path.basename(path)
        frames.append(df)
    if not frames:
        raise RuntimeError(f"No usable CSV rows found in {folder}")
    return pd.concat(frames, ignore_index=True)

benign_df = load_folder("ml/data/benign", 0)
ransom_df = load_folder("ml/data/ransom", 1)
df = pd.concat([benign_df, ransom_df], ignore_index=True)

print(f"Loaded {len(benign_df)} benign windows across {benign_df['group'].nunique()} files")
print(f"Loaded {len(ransom_df)} ransom windows across {ransom_df['group'].nunique()} files\n")

def make_model(scale_pos_weight):
    return xgb.XGBClassifier(
        n_estimators=40,
        max_depth=4,
        learning_rate=0.1,
        subsample=0.8,
        colsample_bytree=0.9,
        scale_pos_weight=scale_pos_weight,
        base_score=0.5,
        eval_metric="logloss",
        random_state=42,
    )

# 1. Leave-One-Workload-Out Validation (no window leakage)
print("=== Leave-One-Workload-Out Validation (threshold=0.80) ===")
for grp in sorted(df["group"].unique()):
    train_df = df[df["group"] != grp]
    val_df = df[df["group"] == grp]

    pos = int((train_df["label"] == 1).sum())
    neg = int((train_df["label"] == 0).sum())
    spw = neg / max(1, pos)

    clf = make_model(spw)
    clf.fit(train_df[FEATURES].astype(np.float32), train_df["label"])
    probs = clf.predict_proba(val_df[FEATURES].astype(np.float32))[:, 1]
    preds = (probs >= THRESHOLD).astype(int)
    true_label = int(val_df["label"].iloc[0])

    if true_label == 1:
        recall = preds.mean()
        print(f"  [RANSOM] {grp:22s} | windows={len(val_df):4d} | recall={recall:.3f} | max_p={probs.max():.3f}")
    else:
        fpr = preds.mean()
        print(f"  [BENIGN] {grp:22s} | windows={len(val_df):4d} | fpr={fpr:.4f}   | max_p={probs.max():.3f}")

# 2. Train final model on all collected data
pos_all = int((df["label"] == 1).sum())
neg_all = int((df["label"] == 0).sum())
final_model = make_model(neg_all / max(1, pos_all))
X_all = df[FEATURES].astype(np.float32)
final_model.fit(X_all, df["label"])

# 3. Export JSON trees to pure C++ and verify numerical parity
feature_index = {name: i for i, name in enumerate(FEATURES)}
trees = [json.loads(t) for t in final_model.get_booster().get_dump(dump_format="json")]

def eval_tree_py(node, row):
    if "leaf" in node:
        return node["leaf"]
    idx = feature_index[node["split"]]
    cond = np.float32(node["split_condition"])
    target_id = node["yes"] if row[idx] < cond else node["no"]
    for child in node["children"]:
        if child["nodeid"] == target_id:
            return eval_tree_py(child, row)
    raise RuntimeError("Missing child node")

ref_probs = final_model.predict_proba(X_all)[:, 1]
max_err = 0.0
for row, ref_p in zip(X_all.values, ref_probs):
    margin = sum(eval_tree_py(t, row) for t in trees)
    p = 1.0 / (1.0 + math.exp(-margin))
    max_err = max(max_err, abs(p - float(ref_p)))

print(f"\nMax Python vs Exported Tree diff: {max_err:.2e}")
assert max_err < 1e-4, "Tree export mismatch! Check base_score."

def emit_node(node, indent="    "):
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
        f"{emit_node(yes_child, indent + '    ')}"
        f"{indent}}} else {{\n"
        f"{emit_node(no_child, indent + '    ')}"
        f"{indent}}}\n"
    )

with open("src/xgb_model.hpp", "w", encoding="utf-8") as out:
    out.write("#pragma once\n#include <cmath>\n\nnamespace xgb_model {\n\n")
    for i, tree in enumerate(trees):
        out.write(f"inline double Tree{i}(const float f[10]) {{\n")
        out.write(emit_node(tree))
        out.write("}\n\n")
    out.write("inline double PredictProbability(const float f[10]) {\n")
    out.write("    double margin = 0.0;\n")
    for i in range(len(trees)):
        out.write(f"    margin += Tree{i}(f);\n")
    out.write("    return 1.0 / (1.0 + std::exp(-margin));\n")
    out.write("}\n\n} // namespace xgb_model\n")

print("Wrote src/xgb_model.hpp successfully.")