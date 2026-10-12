BUILD="$HOME/.local/share/cordial/builds/2.741.0.1061/"

cordial-run \
  --lib-dir "$BUILD" \
  --apk "$BUILD/base.apk" \
  --host-libc \
  --game-activity \
  --profile default \
  --run 0