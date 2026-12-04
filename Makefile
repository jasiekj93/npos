# ------------------------------------------------
# @author Adrian Szczepanski
# @date 06-03-2022
# ------------------------------------------------

# platform
export PLATFORM := Pc32

# project
export project_name := npos

# sysroot (for cross-compilation)
# export sysroot := 

# Directories
project_dir := .
make_dir := $(project_dir)/make

# Documentation directory
export docs_dir := docs

# External libraries
external_names = \
CppUTest \
littlefs \

external_build_options = \
PLATFORM=$(PLATFORM) \
BUILD=$(BUILD) \
libraries \

# Project internal libraries
internal_library_names = \

# Project subprograms
program_names = \
examples/blinking-led \
examples/dual-system \
examples/get-time \
examples/compute-hash \
examples/uart-read-write \
examples/filesystem \
examples/cli \
examples/cli-mdlwr \

# Project libraries
library_names = \
npos-kernel \
npos-sys \
npos-console \
npos-littlefs \
npos-driver \
npos-mdlwr \
npos-driver-emulator \

# optimalization flags
# export debug_optimalization := 
# export release_optimalization := 

# Append rest of Makefile from template
include $(make_dir)/Main.mk

# Enter the internal library or program dependencies (by directory name)
# 	E.g.: if libproject-a depends on libproject-b write the line above:
#	libproject-a: libproject-b
npos-sys: npos-kernel
npos-console: npos-sys npos-kernel
npos-littlefs: npos-sys npos-kernel
npos-driver: npos-sys npos-kernel
npos-mdlwr: npos-console npos-littlefs npos-driver npos-sys npos-kernel
npos-driver-emulator: npos-driver npos-littlefs npos-sys npos-kernel

# Custom targets