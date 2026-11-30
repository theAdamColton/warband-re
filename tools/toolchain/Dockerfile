# GCC 5.4.0 exactly as it built mb_warband_linux 1.174:
#   .comment = "GCC: (Ubuntu 5.4.0-6ubuntu1~16.04.10) 5.4.0 20160609"
# xenial-updates now ships ~16.04.12, so every gcc-5 source package is
# downgraded to ~16.04.10 from hash-pinned debs (tools/toolchain/gcc54.sha256).
FROM ubuntu:16.04@sha256:1f1a2d56de1d604801a9671f301190704c25d604a416f59e03c04f5c6ffee0d6

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        g++-5 binutils libc6-dev make \
 && rm -rf /var/lib/apt/lists/*

COPY debs/ /tmp/debs/
COPY gcc54.sha256 /tmp/debs/
RUN cd /tmp/debs && sha256sum -c --quiet gcc54.sha256 \
 && dpkg -i *.deb \
 && apt-mark hold $(for f in *.deb; do dpkg-deb -f "$f" Package; done) >/dev/null \
 && ! dpkg-query -W -f='${Package} ${Version}\n' | grep -F '~16.04.12' \
 && rm -rf /tmp/debs \
 && ln -sf gcc-5 /usr/bin/gcc && ln -sf g++-5 /usr/bin/g++ \
 && ln -sf gcc-5 /usr/bin/cc && ln -sf g++-5 /usr/bin/c++
