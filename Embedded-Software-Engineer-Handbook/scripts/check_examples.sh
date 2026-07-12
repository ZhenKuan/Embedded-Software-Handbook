#!/usr/bin/env bash

set -u

repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
code_root="$repo_root/code"
tmp_dir=""
if ! tmp_dir=$(mktemp -d 2>/dev/null); then
    if ! tmp_dir=$(mktemp -d -t handbook-examples 2>/dev/null); then
        printf 'FAIL check_examples: could not create a temporary directory\n'
        exit 1
    fi
fi

cleanup() {
    if [[ -n "$tmp_dir" && "$tmp_dir" != "/" && -d "$tmp_dir" ]]; then
        rm -rf -- "$tmp_dir"
    fi
}
trap cleanup EXIT

c_flags=(
    -std=c17
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wsign-conversion
    -Wshadow
    -Wundef
)

cpp_flags=(
    -std=c++20
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wsign-conversion
    -Wshadow
    -Wundef
)

c_compilers=()
cxx_compilers=()
c_missing=()
cxx_missing=()

if [[ -n "${CC:-}" ]]; then
    if command -v "$CC" >/dev/null 2>&1; then
        c_compilers+=("$CC")
    else
        c_missing+=("$CC (CC override)")
    fi
else
    for candidate in gcc clang; do
        if command -v "$candidate" >/dev/null 2>&1; then
            c_compilers+=("$candidate")
        else
            c_missing+=("$candidate")
        fi
    done
fi

if [[ -n "${CXX:-}" ]]; then
    if command -v "$CXX" >/dev/null 2>&1; then
        cxx_compilers+=("$CXX")
    else
        cxx_missing+=("$CXX (CXX override)")
    fi
else
    for candidate in g++ clang++; do
        if command -v "$candidate" >/dev/null 2>&1; then
            cxx_compilers+=("$candidate")
        else
            cxx_missing+=("$candidate")
        fi
    done
fi

failure=0
compiled=0
c_sources=()
cpp_sources=()

if [[ -d "$code_root" ]]; then
    while IFS= read -r -d '' source; do
        c_sources+=("$source")
    done < <(find "$code_root" -type f -name '*.c' -print0 2>/dev/null)

    while IFS= read -r -d '' source; do
        cpp_sources+=("$source")
    done < <(find "$code_root" -type f -name '*.cpp' -print0 2>/dev/null)
fi

for compiler in "${c_missing[@]}"; do
    printf 'SKIP C compiler: %s not found\n' "$compiler"
done

for compiler in "${cxx_missing[@]}"; do
    printf 'SKIP C++ compiler: %s not found\n' "$compiler"
done

object_index=0

if [[ ${#c_sources[@]} -eq 0 ]]; then
    printf 'SKIP C: no .c files under code/\n'
fi

for source in "${c_sources[@]}"; do
    if [[ ${#c_compilers[@]} -eq 0 ]]; then
        printf 'SKIP C: no C17 compiler found (%s)\n' "${source#$repo_root/}"
        continue
    fi

    for compiler in "${c_compilers[@]}"; do
        object_index=$((object_index + 1))
        object="$tmp_dir/example-$object_index.o"
        if "$compiler" "${c_flags[@]}" -c "$source" -o "$object"; then
            printf 'PASS C [%s]: %s\n' "$compiler" "${source#$repo_root/}"
            compiled=$((compiled + 1))
        else
            printf 'FAIL C [%s]: %s\n' "$compiler" "${source#$repo_root/}"
            failure=1
        fi
    done
done

if [[ ${#cpp_sources[@]} -eq 0 ]]; then
    printf 'SKIP C++: no .cpp files under code/\n'
fi

for source in "${cpp_sources[@]}"; do
    if [[ ${#cxx_compilers[@]} -eq 0 ]]; then
        printf 'SKIP C++: no C++20 compiler found (%s)\n' "${source#$repo_root/}"
        continue
    fi

    for compiler in "${cxx_compilers[@]}"; do
        object_index=$((object_index + 1))
        object="$tmp_dir/example-$object_index.o"
        if "$compiler" "${cpp_flags[@]}" -c "$source" -o "$object"; then
            printf 'PASS C++ [%s]: %s\n' "$compiler" "${source#$repo_root/}"
            compiled=$((compiled + 1))
        else
            printf 'FAIL C++ [%s]: %s\n' "$compiler" "${source#$repo_root/}"
            failure=1
        fi
    done
done

if command -v cppcheck >/dev/null 2>&1; then
    if [[ ${#c_sources[@]} -eq 0 && ${#cpp_sources[@]} -eq 0 ]]; then
        printf 'SKIP cppcheck: no .c/.cpp files under code/\n'
    else
        for source in "${c_sources[@]}"; do
            if cppcheck --enable=warning,performance,portability \
                --error-exitcode=1 --std=c17 "$source"; then
                printf 'PASS cppcheck C: %s\n' "${source#$repo_root/}"
            else
                printf 'FAIL cppcheck C: %s\n' "${source#$repo_root/}"
                failure=1
            fi
        done
        for source in "${cpp_sources[@]}"; do
            if cppcheck --enable=warning,performance,portability \
                --error-exitcode=1 --std=c++20 "$source"; then
                printf 'PASS cppcheck C++: %s\n' "${source#$repo_root/}"
            else
                printf 'FAIL cppcheck C++: %s\n' "${source#$repo_root/}"
                failure=1
            fi
        done
    fi
else
    printf 'SKIP cppcheck: tool not found\n'
fi

if command -v clang-tidy >/dev/null 2>&1; then
    if [[ ${#c_sources[@]} -eq 0 && ${#cpp_sources[@]} -eq 0 ]]; then
        printf 'SKIP clang-tidy: no .c/.cpp files under code/\n'
    else
        for source in "${c_sources[@]}"; do
            if clang-tidy --warnings-as-errors='*' "$source" -- "${c_flags[@]}"; then
                printf 'PASS clang-tidy C: %s\n' "${source#$repo_root/}"
            else
                printf 'FAIL clang-tidy C: %s\n' "${source#$repo_root/}"
                failure=1
            fi
        done
        for source in "${cpp_sources[@]}"; do
            if clang-tidy --warnings-as-errors='*' "$source" -- "${cpp_flags[@]}"; then
                printf 'PASS clang-tidy C++: %s\n' "${source#$repo_root/}"
            else
                printf 'FAIL clang-tidy C++: %s\n' "${source#$repo_root/}"
                failure=1
            fi
        done
    fi
else
    printf 'SKIP clang-tidy: tool not found\n'
fi

if [[ $failure -ne 0 ]]; then
    printf 'FAIL check_examples\n'
    exit 1
fi

if [[ $compiled -eq 0 ]]; then
    printf 'SKIP check_examples: no example was compiled\n'
else
    printf 'PASS check_examples: %d compilation check(s) passed\n' "$compiled"
fi
