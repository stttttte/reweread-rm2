set -e
docker run --rm --platform linux/amd64 \
  -v rm2_sdk:/opt/codex/rm2 \
  -v "$HOME/Desktop/reweread-rm2/downloads:/sdk" \
  rm2build:py \
  bash -c "which python python3; cd /sdk && chmod +x rm2-sdk-5.2.96.sh && ./rm2-sdk-5.2.96.sh -y -d /opt/codex/rm2/5.2.96 && echo INSTALL_DONE && ls /opt/codex/rm2/5.2.96/"
