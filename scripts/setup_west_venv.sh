#!/usr/bin/env bash
#
# Create an isolated Python 3 virtual environment for the RTOS-SDK under /opt.
#
# Nothing is installed into the system Python, the user site-packages, or
# /usr/local.  The script only writes the venv directory and appends an
# activation hook to that venv's own bin/activate file.
#
# Default venv: /opt/rtos-sdk-venv
# Usage:
#   ./scripts/setup_west_venv.sh
#   ./scripts/setup_west_venv.sh --venv-dir /opt/rtos-sdk-venv
#   ./scripts/setup_west_venv.sh --recreate
#
# Creating a directory directly under /opt normally needs sudo.  When the
# parent is not writable the script uses sudo only for "install -d"/"chown";
# the Python packages are still installed by the invoking user inside the venv.

set -euo pipefail

if [ "$(id -u)" -eq 0 ] && [ -n "${SUDO_USER:-}" ]; then
	echo "error: run this script as ${SUDO_USER}, not with sudo." >&2
	echo "The script invokes sudo only for /opt directory creation." >&2
	exit 1
fi

SDK_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
VENV_DIR="${VENV_DIR:-/opt/rtos-sdk-venv}"
PYTHON="${PYTHON:-python3}"
RECREATE=0

WEST_VERSION="${WEST_VERSION:-1.5.0}"
CMAKE_VERSION="${CMAKE_VERSION:-3.28.3}"
NINJA_VERSION="${NINJA_VERSION:-1.11.1.1}"
KCONFIGLIB_VERSION="${KCONFIGLIB_VERSION:-14.1.0}"

usage() {
	cat <<EOF
Usage: $0 [options]

Options:
  --venv-dir DIR   virtual environment directory (default: $VENV_DIR)
  --recreate       remove an existing venv and create it again
  -h, --help       show this help

Environment overrides:
  PYTHON, WEST_VERSION, CMAKE_VERSION, NINJA_VERSION, KCONFIGLIB_VERSION
EOF
}

while [ "$#" -gt 0 ]; do
	case "$1" in
	--venv-dir)
		[ "$#" -ge 2 ] || { echo "--venv-dir needs a value" >&2; exit 2; }
		VENV_DIR="$2"
		shift 2
		;;
	--recreate)
		RECREATE=1
		shift
		;;
	-h|--help)
		usage
		exit 0
		;;
	*)
		echo "unknown option: $1" >&2
		usage >&2
		exit 2
		;;
	esac
done

if ! command -v "$PYTHON" >/dev/null 2>&1; then
	echo "error: $PYTHON not found" >&2
	exit 1
fi
if ! "$PYTHON" -c "import venv" >/dev/null 2>&1; then
	echo "error: the Python venv module is missing." >&2
	echo "On Debian/Ubuntu install python3-venv (or python3-full)." >&2
	exit 1
fi

# Create/chown only the venv directory.  The sudo call is limited to /opt
# directory ownership; no package manager or global pip is touched.
ensure_venv_dir() {
	if [ -d "$VENV_DIR" ] && [ "$RECREATE" -eq 1 ]; then
		echo "[setup] removing existing $VENV_DIR"
		if [ -w "$VENV_DIR" ]; then
			rm -rf -- "$VENV_DIR"
		elif ! sudo rm -rf -- "$VENV_DIR"; then
			echo "error: could not remove $VENV_DIR (sudo required)." >&2
			exit 1
		fi
	fi

	if [ ! -d "$VENV_DIR" ]; then
		local parent
		parent="$(dirname "$VENV_DIR")"
		if [ -w "$parent" ]; then
			mkdir -p -- "$VENV_DIR"
		else
			if ! command -v sudo >/dev/null 2>&1; then
				echo "error: $parent is not writable and sudo is unavailable." >&2
				echo "Re-run with a writable --venv-dir or as a user with sudo." >&2
				exit 1
			fi
			echo "[setup] creating $VENV_DIR (sudo may ask for your password)"
			if ! sudo install -d -m 0755 -o "$(id -un)" -g "$(id -gn)" "$VENV_DIR"; then
				echo "error: could not create $VENV_DIR." >&2
				echo "Run this script from an interactive terminal with sudo rights," >&2
				echo "or choose a writable directory with --venv-dir DIR." >&2
				exit 1
			fi
		fi
	fi

	if [ ! -w "$VENV_DIR" ]; then
		if ! command -v sudo >/dev/null 2>&1; then
			echo "error: $VENV_DIR is not writable and sudo is unavailable." >&2
			exit 1
		fi
		echo "[setup] taking ownership of $VENV_DIR"
		if ! sudo chown -R "$(id -u):$(id -g)" "$VENV_DIR"; then
			echo "error: could not chown $VENV_DIR." >&2
			exit 1
		fi
	fi
}

ensure_venv_dir

if [ ! -x "$VENV_DIR/bin/python" ]; then
	echo "[setup] creating isolated venv at $VENV_DIR"
	"$PYTHON" -m venv "$VENV_DIR"
else
	echo "[setup] reusing existing venv at $VENV_DIR"
fi

VENV_PY="$VENV_DIR/bin/python"
VENV_PIP="$VENV_DIR/bin/pip"

echo "[setup] upgrading venv pip/setuptools/wheel"
"$VENV_PY" -m pip install --disable-pip-version-check --upgrade \
	pip setuptools wheel

echo "[setup] installing west/cmake/ninja/kconfiglib into the venv"
"$VENV_PY" -m pip install --disable-pip-version-check --no-cache-dir \
	"west==${WEST_VERSION}" \
	"cmake==${CMAKE_VERSION}" \
	"ninja==${NINJA_VERSION}" \
	"kconfiglib==${KCONFIGLIB_VERSION}"

# Make upstream west recognize this repository as a workspace.  Without the
# manifest.path config, `west list`/`west update` refuse to run in the venv.
WEST_CONFIG="$SDK_DIR/.west/config"
mkdir -p "$SDK_DIR/.west"
if [ ! -f "$WEST_CONFIG" ]; then
	printf '[manifest]\npath = .\nfile = west.yml\n' >"$WEST_CONFIG"
elif ! grep -q '^\[manifest\]' "$WEST_CONFIG"; then
	printf '\n[manifest]\npath = .\nfile = west.yml\n' >>"$WEST_CONFIG"
fi

# Make `west config` in the activated environment use the SDK's single-level
# selector, while all other west commands are forwarded to the venv's upstream
# west module.  This keeps the original SDK requirement without replacing the
# installed upstream west entry point.
ACTIVATE="$VENV_DIR/bin/activate"
HOOK_MARK="# RTOS-SDK west wrapper"

if [ -f "$ACTIVATE" ] && ! grep -qF "$HOOK_MARK" "$ACTIVATE"; then
	echo "[setup] adding SDK west hook to $ACTIVATE"
	cat >>"$ACTIVATE" <<EOF

$HOOK_MARK
case ":\${PATH}:" in
	*":${SDK_DIR}/scripts:"*) ;;
	*) export PATH="${SDK_DIR}/scripts:\${PATH}" ;;
esac
EOF
fi

echo "[setup] verifying toolchain"
"$VENV_DIR/bin/west" --version
"$VENV_DIR/bin/cmake" --version | head -n 1
"$VENV_DIR/bin/ninja" --version
"$VENV_PY" -c 'import kconfiglib; print("kconfiglib", ".".join(map(str, kconfiglib.VERSION)))'

echo "[setup] verifying activation hook"
(
	# shellcheck disable=SC1090
	source "$VENV_DIR/bin/activate"
	echo "  west -> $(command -v west)"
	west --version
)

if ! command -v arm-none-eabi-gcc >/dev/null 2>&1; then
	echo "[setup] warning: arm-none-eabi-gcc is not in PATH." >&2
	echo "          The SDK needs the ARM GNU toolchain; install it system-wide." >&2
fi

cat <<EOF

Setup complete.  The venv is isolated under:
  $VENV_DIR

Activate it before each use (every new shell):
  source $VENV_DIR/bin/activate

Then:
  west --version
  west config                 # SDK single-level defconfig selector
  west build -b <defconfig>
  cmake --version
  ninja --version

The activation hook prepends $SDK_DIR/scripts so "west config"
uses the SDK selector. Other west commands are forwarded to the venv's
upstream west. Deactivate with:
  deactivate
EOF
