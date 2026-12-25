#!/usr/bin/env sh

# Source this file; do not execute it in a child shell:
#   . ./scripts/utils/activate_toolchain.sh

if [ -z "${JRE8BOS_TOOLROOT:-}" ]; then
    JRE8BOS_TOOLROOT="$HOME/.local/jre8bos-tools"
fi
export JRE8BOS_TOOLROOT

prepend_if_directory() {
    if [ -d "$1" ]; then
        PATH="$1:$PATH"
    fi
}

prepend_if_directory "$JRE8BOS_TOOLROOT/minipro"
prepend_if_directory "$JRE8BOS_TOOLROOT/openocd/bin"
prepend_if_directory "$JRE8BOS_TOOLROOT/avrdude"
prepend_if_directory "$JRE8BOS_TOOLROOT/avr8-gnu-toolchain/bin"
prepend_if_directory "$JRE8BOS_TOOLROOT/z88dk/bin"
prepend_if_directory "$JRE8BOS_TOOLROOT/cc65/bin"
prepend_if_directory "$JRE8BOS_TOOLROOT/make/bin"
# Opt in; these CPU ports do not yet have firmware build targets.
if [ "${JRE8BOS_INCLUDE_PLANNED:-0}" = 1 ]; then
    prepend_if_directory "$JRE8BOS_TOOLROOT/cmoc/bin"
    prepend_if_directory "$JRE8BOS_TOOLROOT/lwtools/bin"
    prepend_if_directory "$JRE8BOS_TOOLROOT/m68k-elf/bin"
    prepend_if_directory "$JRE8BOS_TOOLROOT/vbcc/bin"
    if [ -d "$JRE8BOS_TOOLROOT/vbcc" ]; then
        VBCC="$JRE8BOS_TOOLROOT/vbcc"
        export VBCC
    fi
fi
export PATH

if [ -d "$JRE8BOS_TOOLROOT/z88dk/lib/config" ]; then
    ZCCCFG="$JRE8BOS_TOOLROOT/z88dk/lib/config"
    export ZCCCFG
fi

printf 'JRE8BOS_TOOLROOT=%s\n' "$JRE8BOS_TOOLROOT"
for command_name in make cl65 zcc avr-gcc avr-objcopy avr-size avrdude openocd minipro pwsh; do
    if command -v "$command_name" >/dev/null 2>&1; then
        printf 'found   %-12s %s\n' "$command_name" "$(command -v "$command_name")"
    else
        printf 'missing %-12s\n' "$command_name"
    fi
done
if [ "${JRE8BOS_INCLUDE_PLANNED:-0}" = 1 ]; then
    for command_name in cmoc lwasm lwlink lwar m68k-elf-gcc m68k-elf-as m68k-elf-ld m68k-elf-objcopy m68k-elf-objdump vc vbccm68k vasmm68k_mot vlink; do
        if command -v "$command_name" >/dev/null 2>&1; then
            printf 'planned found   %-18s %s\n' "$command_name" "$(command -v "$command_name")"
        else
            printf 'planned missing %-18s\n' "$command_name"
        fi
    done
fi
