################################################################################
#
# kanso-clang
#
# Clang, clangd, LLD and libclang for the machine Kanso runs on, compiled by the SDK's
# GCC. Buildroot 2024.02 has clang 15 and removes it from the target.
#
# LLVM is linked into each program. Mesa needs libLLVM-15.so on the same
# system, and a second libLLVM.so would only invite mix-ups. No libc++ and no
# compiler-rt: programs clang builds use the system's libstdc++ and libgcc_s.
#
################################################################################

KANSO_CLANG_VERSION = 21.1.8
KANSO_CLANG_VERSION_MAJOR = 21
KANSO_CLANG_SOURCE = llvm-project-$(KANSO_CLANG_VERSION).src.tar.xz
KANSO_CLANG_SITE = https://github.com/llvm/llvm-project/releases/download/llvmorg-$(KANSO_CLANG_VERSION)
KANSO_CLANG_LICENSE = Apache-2.0 with LLVM exceptions
KANSO_CLANG_LICENSE_FILES = llvm/LICENSE.TXT clang/LICENSE.TXT lld/LICENSE.TXT
KANSO_CLANG_SUBDIR = llvm
KANSO_CLANG_SUPPORTS_IN_SOURCE_BUILD = NO
KANSO_CLANG_CMAKE_BACKEND = ninja
KANSO_CLANG_DEPENDENCIES = host-python3 zlib

KANSO_CLANG_COMPONENTS = \
	clang clangd clang-resource-headers libclang libclang-headers lld \
	llvm-ar llvm-ranlib llvm-nm llvm-objcopy llvm-strip llvm-objdump \
	llvm-readobj llvm-readelf llvm-symbolizer

# LLVM first builds its table generators for the build machine, in NATIVE/.
KANSO_CLANG_CONF_OPTS = \
	-DCMAKE_BUILD_TYPE=Release \
	-DLLVM_ENABLE_PROJECTS="clang;clang-tools-extra;lld" \
	-DLLVM_TARGETS_TO_BUILD=X86 \
	-DLLVM_HOST_TRIPLE=$(GNU_TARGET_NAME) \
	-DLLVM_DEFAULT_TARGET_TRIPLE=$(GNU_TARGET_NAME) \
	-DCROSS_TOOLCHAIN_FLAGS_NATIVE="-DCMAKE_C_COMPILER=$(CMAKE_HOST_C_COMPILER);-DCMAKE_CXX_COMPILER=$(CMAKE_HOST_CXX_COMPILER)" \
	-DLLVM_DISTRIBUTION_COMPONENTS="$(subst $(space),;,$(strip $(KANSO_CLANG_COMPONENTS)))" \
	-DBUILD_SHARED_LIBS=OFF \
	-DLLVM_BUILD_LLVM_DYLIB=OFF \
	-DLLVM_LINK_LLVM_DYLIB=OFF \
	-DCLANG_LINK_CLANG_DYLIB=OFF \
	-DLLVM_PARALLEL_LINK_JOBS=1 \
	-DLLVM_ENABLE_ZLIB=FORCE_ON \
	-DLLVM_ENABLE_ZSTD=OFF \
	-DLLVM_ENABLE_LIBXML2=OFF \
	-DLLVM_ENABLE_LIBEDIT=OFF \
	-DLLVM_ENABLE_BINDINGS=OFF \
	-DLLVM_APPEND_VC_REV=OFF \
	-DLLVM_INCLUDE_TESTS=OFF \
	-DLLVM_INCLUDE_EXAMPLES=OFF \
	-DLLVM_INCLUDE_BENCHMARKS=OFF \
	-DLLVM_INCLUDE_DOCS=OFF \
	-DCLANG_INCLUDE_TESTS=OFF \
	-DCLANG_INCLUDE_DOCS=OFF \
	-DCLANG_ENABLE_STATIC_ANALYZER=OFF \
	-DCLANG_TIDY_ENABLE_STATIC_ANALYZER=OFF \
	-DCLANGD_TIDY_CHECKS=OFF \
	-DCLANGD_BUILD_DEXP=OFF \
	-DCLANG_PLUGIN_SUPPORT=OFF

define KANSO_CLANG_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(HOST_DIR)/bin/ninja -j$(PARALLEL_JOBS) \
		-C $(KANSO_CLANG_BUILDDIR) distribution
endef

define KANSO_CLANG_INSTALL_TARGET_CMDS
	DESTDIR=$(TARGET_DIR) $(TARGET_MAKE_ENV) $(HOST_DIR)/bin/ninja \
		-C $(KANSO_CLANG_BUILDDIR) install-distribution-stripped
	ln -sfn clang-$(KANSO_CLANG_VERSION_MAJOR) $(TARGET_DIR)/usr/bin/clang
	ln -sfn clang $(TARGET_DIR)/usr/bin/clang++
endef

$(eval $(cmake-package))
