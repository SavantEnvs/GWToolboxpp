# syntax=docker/dockerfile:1.7
#
# Commit image for GWToolbox++: the OS-independent parsers (Gw.dat textures + compressed entries,
# INI/JSON settings) built as libFuzzer harnesses by mayhem/build.sh.
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# glaze (header-only JSON library used by Utils/SettingsDoc), the version upstream's vcpkg baseline
# (vcpkg-configuration.json, 2b65c20f) pins: 7.6.0, same tarball as vcpkg's port (SHA512 210f0fc2...).
USER root
ARG GLAZE_VER=7.6.0
ARG GLAZE_SHA256=839cd7bd2bda4db1a4e973f18851c2ecdccf82c75512453f68b2389d43a3e8ad
RUN d=/opt/toolchains/deps/glaze-${GLAZE_VER} && mkdir -p "$d/src" \
 && curl -fsSL -o /tmp/glaze.tgz https://github.com/stephenberry/glaze/archive/refs/tags/v${GLAZE_VER}.tar.gz \
 && echo "${GLAZE_SHA256}  /tmp/glaze.tgz" | sha256sum -c - \
 && tar -xzf /tmp/glaze.tgz --strip-components=1 -C "$d/src" \
 && ln -s src/include "$d/include" \
 && rm -f /tmp/glaze.tgz && chmod -R a+rX "$d"

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
