FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# Dependencies from Debian (pinned via SOURCE_DATE_EPOCH / the dated base).
# Upstream resolves these through Conan; Debian trixie ships compatible versions
# of boost, OpenSSL, lz4, xxhash, fast_float, date, sqlite3 and gtest/gmock.
USER root
RUN apt-get update && apt-get install -y --no-install-recommends \
        cmake ninja-build libboost1.88-all-dev libssl-dev \
        libfast-float-dev libhowardhinnant-date-dev libxxhash-dev liblz4-dev \
        libgtest-dev libgmock-dev libsqlite3-dev ca-certificates git \
    && rm -rf /var/lib/apt/lists/*

# Dependencies Debian lacks (or ships at another version), from pinned commits,
# built uninstrumented with DWARF 3 into /opt/toolchains/deps (static libs only):
#   secp256k1  bitcoin-core/secp256k1 v0.8.0 (as in upstream conan.lock); mpt-crypto
#              also needs its private headers, installed under include/private
#   ed25519    floodyberry/ed25519-donna (Conan's ed25519/2015.03)
#   mpt-crypto XRPLF/mpt-crypto tag 1.0.5 (as in upstream conan.lock)
RUN set -eux; \
    D=/opt/toolchains/deps; mkdir -p $D; \
    git clone https://github.com/bitcoin-core/secp256k1 $D/secp256k1-0.8.0/src; \
    git -C $D/secp256k1-0.8.0/src checkout 18f07c42218765cd46148d74d9fe575795f56dce; \
    cmake -S $D/secp256k1-0.8.0/src -B /tmp/secp -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DCMAKE_C_FLAGS="-g -gdwarf-3" -DBUILD_SHARED_LIBS=OFF -DSECP256K1_BUILD_TESTS=OFF \
        -DSECP256K1_BUILD_EXHAUSTIVE_TESTS=OFF -DSECP256K1_BUILD_BENCHMARK=OFF -DSECP256K1_BUILD_CTIME_TESTS=OFF \
        -DSECP256K1_BUILD_EXAMPLES=OFF -DSECP256K1_ENABLE_MODULE_RECOVERY=ON \
        -DCMAKE_INSTALL_PREFIX=$D/secp256k1-0.8.0 -DCMAKE_INSTALL_LIBDIR=lib; \
    cmake --build /tmp/secp; cmake --install /tmp/secp; \
    mkdir -p $D/secp256k1-0.8.0/include/private; cp -r $D/secp256k1-0.8.0/src/src/. $D/secp256k1-0.8.0/include/private/; \
    git clone https://github.com/floodyberry/ed25519-donna $D/ed25519-2015.03/src; \
    git -C $D/ed25519-2015.03/src checkout 8757bd4cd209cb032853ece0ce413f122eef212c; \
    mkdir -p $D/ed25519-2015.03/include $D/ed25519-2015.03/lib /tmp/ed; \
    clang -O2 -g -gdwarf-3 -fPIC -c $D/ed25519-2015.03/src/ed25519.c -o /tmp/ed/ed25519.o; \
    ar rcs $D/ed25519-2015.03/lib/libed25519.a /tmp/ed/ed25519.o; \
    cp $D/ed25519-2015.03/src/ed25519.h $D/ed25519-2015.03/include/; \
    git clone https://github.com/XRPLF/mpt-crypto $D/mpt-crypto-1.0.5/src; \
    git -C $D/mpt-crypto-1.0.5/src checkout 3baaaac33dadec3e649846e487f452c5b6b2d825; \
    mkdir -p /tmp/mpt $D/mpt-crypto-1.0.5/lib; cd /tmp/mpt; S=$D/mpt-crypto-1.0.5/src; \
    for f in bulletproof_aggregated commitments elgamal bsgs_dlp mpt_scalar proof_pok_sk proof_compact_standard proof_compact_clawback proof_compact_convertback; do \
        clang -O2 -g -gdwarf-3 -fPIC -DSECP256K1_WIDEMUL_INT128 -I$S/include -I$D/secp256k1-0.8.0/include -c $S/src/$f.c -o $f.o; done; \
    clang++ -std=c++20 -O2 -g -gdwarf-3 -fPIC -DSECP256K1_WIDEMUL_INT128 -I$S/include -I$D/secp256k1-0.8.0/include -c $S/src/utility/mpt_utility.cpp -o mpt_utility.o; \
    ar rcs $D/mpt-crypto-1.0.5/lib/libmpt-crypto.a *.o; \
    cp -r $S/include $D/mpt-crypto-1.0.5/include; \
    cd /; rm -rf /tmp/ed /tmp/mpt /tmp/secp $D/secp256k1-0.8.0/lib/cmake $D/secp256k1-0.8.0/lib/pkgconfig; chmod -R a+rX,go-w $D

# nudb (header-only) cppalliance/NuDB tag 2.0.9 (as in upstream conan.lock)
RUN set -eux; D=/opt/toolchains/deps; \
    git clone https://github.com/cppalliance/NuDB $D/nudb-2.0.9/src; \
    git -C $D/nudb-2.0.9/src checkout b73939eb5acef6f50d7d6aa255ac088708d1acb5; \
    ln -s src/include $D/nudb-2.0.9/include; chmod -R a+rX,go-w $D/nudb-2.0.9

# soci SOCI/soci tag v4.1.4 (as in upstream conan.lock; sqlite3 + boost backends, as in
# conanfile.py), static, for libxrpl's rdb module and server/{Manifest,State,Vacuum,Wallet}.
RUN set -eux; D=/opt/toolchains/deps; \
    git clone https://github.com/SOCI/soci $D/soci-4.1.4/src; \
    git -C $D/soci-4.1.4/src checkout 3b09d4e8b544a35774d4779eeb805a8e589f3c05; \
    git -C $D/soci-4.1.4/src submodule update --init --recursive; \
    cmake -S $D/soci-4.1.4/src -B /tmp/soci -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
        -DCMAKE_CXX_FLAGS="-g -gdwarf-3" -DCMAKE_C_FLAGS="-g -gdwarf-3" -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
        -DSOCI_SHARED=OFF -DSOCI_STATIC=ON -DSOCI_LTO=OFF -DSOCI_TESTS=OFF -DWITH_BOOST=ON -DSOCI_SQLITE3=ON \
        -DSOCI_EMPTY=OFF -DSOCI_DB2=OFF -DSOCI_FIREBIRD=OFF -DSOCI_MYSQL=OFF -DSOCI_ODBC=OFF \
        -DSOCI_ORACLE=OFF -DSOCI_POSTGRESQL=OFF \
        -DCMAKE_INSTALL_PREFIX=$D/soci-4.1.4 -DCMAKE_INSTALL_LIBDIR=lib; \
    cmake --build /tmp/soci; cmake --install /tmp/soci; rm -rf /tmp/soci; chmod -R a+rX,go-w $D/soci-4.1.4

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
