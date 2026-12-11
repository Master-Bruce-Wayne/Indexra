"""Embed UTF-8 hex arguments with a local all-MiniLM-L6-v2 ONNX model."""
import os
from pathlib import Path
import sys

import numpy as np
import onnxruntime as ort
from tokenizers import Tokenizer


def model_dir():
    """Use the explicit model directory, or find a complete cached snapshot."""
    if os.environ.get("INDEXRA_MODEL_DIR"):
        return Path(os.environ["INDEXRA_MODEL_DIR"])
    root = Path(os.environ.get("HF_HOME", Path.home() / ".cache" / "huggingface"))
    snapshots = (
        root / "hub" / "models--sentence-transformers--all-MiniLM-L6-v2"
        / "snapshots"
    )
    candidates = sorted(snapshots.glob("*"))
    return next(
        (p for p in reversed(candidates)
         if (p / "onnx" / "model.onnx").is_file()
         and (p / "tokenizer.json").is_file()),
        snapshots,
    )


def main():
    root = model_dir()
    tokenizer = Tokenizer.from_file(str(root / "tokenizer.json"))
    tokenizer.enable_truncation(max_length=256)
    tokenizer.enable_padding()
    texts = [bytes.fromhex(arg).decode("utf-8") for arg in sys.argv[1:]]
    if not texts:
        return
    batch = tokenizer.encode_batch(texts)
    session = ort.InferenceSession(
        str(root / "onnx" / "model.onnx"), providers=["CPUExecutionProvider"]
    )
    values = {
        "input_ids": np.array([e.ids for e in batch], dtype=np.int64),
        "attention_mask": np.array([e.attention_mask for e in batch], dtype=np.int64),
        "token_type_ids": np.array([e.type_ids for e in batch], dtype=np.int64),
    }
    inputs = {entry.name: values[entry.name] for entry in session.get_inputs()}
    token_embeddings = session.run(None, inputs)[0]
    # Ignore padding when averaging token embeddings into one sentence vector.
    mask = values["attention_mask"][..., None]
    vectors = (token_embeddings * mask).sum(axis=1) / np.maximum(mask.sum(axis=1), 1)
    for vector in vectors:
        print(" ".join(format(float(x), ".9g") for x in vector))


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"Embedding failed: {exc}", file=sys.stderr)
        sys.exit(1)
