#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
rev=388ffb2eb7d3ba39d9c6b39272f2d6a47b1dc454
if [[ ! -d engine/.git ]]; then git init -q engine; fi
if [[ ! -f engine/include/tinyasr.h ]]; then
 git -C engine sparse-checkout set src include
 git -C engine remote get-url origin >/dev/null 2>&1 || git -C engine remote add origin https://github.com/dkaraush/tinyasr.git
 git -C engine fetch --depth=1 --filter=blob:none origin "$rev"
 git -C engine checkout --detach "$rev"
fi
[[ $(git -C engine rev-parse HEAD) == "$rev" ]]
cargo build --manifest-path engine/Cargo.toml --release --features c-api
mkdir -p models
download(){
 local file=models/$1
 if [[ ! -f $file.gz ]] || ! echo "$2  $file.gz" | sha256sum --check --status; then
 curl -fsSL --retry 3 "https://huggingface.co/TelegramMessenger/TinyASR/resolve/0b8ad96c026b90e3d47e20fa2b3d7b0c87a68239/$file.gz" -o "$file.gz.part"
 echo "$2  $file.gz.part" | sha256sum -c
 mv "$file.gz.part" "$file.gz"
 fi
 gzip -dc "$file.gz" > "$file.part"
 mv "$file.part" "$file"
}
download en-ru-uk.tzf 5215d4e6c90b9c119f1267862d83833ba5b6ea9c28c5df4ebefe4265e26f2f53
download silero_vad.onnx 4f4fd094f7d05a852d037c5c190c91fd2c0b87047f4f788da63ad7322e7fbc13
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 3
