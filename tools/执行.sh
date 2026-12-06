#!/system/bin/sh
# LS AETHER 菜单启动脚本
DIR=$(cd "$(dirname "$0")" 2>/dev/null; pwd)
chmod 755 "$DIR/LSAETHER菜单" 2>/dev/null
cd "$DIR" || exit 1
exec ./LSAETHER菜单
