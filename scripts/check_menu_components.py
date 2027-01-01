import re
import sys
from pathlib import Path

"""
CI 菜单 component 漂移检查：
对比 backend/init.sql 中 sys_menu 的 component 字符串与
frontend/src/views 下实际存在的 .vue 文件，发现不一致时非零退出。
"""

REPO_ROOT = Path(__file__).resolve().parents[1]
INIT_SQL = REPO_ROOT / "backend" / "init.sql"
VIEWS_DIR = REPO_ROOT / "frontend" / "src" / "views"

INSERT_RE = re.compile(
    r"INSERT\s+INTO\s+public\.sys_menu\s*\(([^)]*)\)\s*VALUES\s*",
    re.IGNORECASE,
)


def parse_tuple(text, pos):
    """
    # 从 text[pos]（'('）开始解析一个 VALUES 元组
    # 返回 (值列表, 各值是否为带引号字符串, 元组右括号之后的位置)
    """
    values = []
    quoted = []
    cur = ""
    in_str = False
    was_quoted = False
    i = pos + 1
    while i < len(text):
        ch = text[i]
        if in_str:
            if ch == "'":
                # SQL 中 '' 表示转义的单引号
                if i + 1 < len(text) and text[i + 1] == "'":
                    cur += "'"
                    i += 2
                    continue
                in_str = False
            else:
                cur += ch
            i += 1
            continue
        if ch == "'":
            in_str = True
            was_quoted = True
            cur = ""
            i += 1
        elif ch == ",":
            values.append(cur)
            quoted.append(was_quoted)
            cur = ""
            was_quoted = False
            i += 1
        elif ch == ")":
            values.append(cur)
            quoted.append(was_quoted)
            return values, quoted, i + 1
        else:
            cur += ch
            i += 1
    raise ValueError("VALUES 元组未闭合")


def extract_components(sql_text):
    """
    # 提取所有 sys_menu 插入语句中非空（带引号）的 component 值
    """
    components = []
    for match in INSERT_RE.finditer(sql_text):
        columns = [c.strip().strip('"') for c in match.group(1).split(",")]
        if "component" not in columns:
            continue
        idx = columns.index("component")
        pos = match.end()
        while pos < len(sql_text):
            while pos < len(sql_text) and sql_text[pos] in " \t\r\n,":
                pos += 1
            if pos >= len(sql_text) or sql_text[pos] != "(":
                break
            values, is_quoted, pos = parse_tuple(sql_text, pos)
            if len(values) != len(columns):
                raise ValueError("元组字段数与列清单不一致")
            if is_quoted[idx]:
                components.append(values[idx])
            # 分号表示本条语句结束
            j = pos
            while j < len(sql_text) and sql_text[j] in " \t\r\n":
                j += 1
            if j < len(sql_text) and sql_text[j] == ";":
                break
    return components


def main():
    if not INIT_SQL.exists():
        print(f"未找到 {INIT_SQL}")
        return 1
    components = extract_components(INIT_SQL.read_text(encoding="utf-8-sig"))
    if not components:
        print("init.sql 中未找到任何 sys_menu 的 component 值")
        return 1

    missing = []
    for component in components:
        if not component.startswith("/"):
            missing.append((component, "component 应以 / 开头"))
            continue
        vue_file = VIEWS_DIR / (component.lstrip("/") + ".vue")
        if not vue_file.exists():
            missing.append(
                (component, f"缺少文件 {vue_file.relative_to(VIEWS_DIR)}"))

    print(f"共检查 {len(components)} 个菜单组件")
    if missing:
        for component, reason in missing:
            print(f"漂移: {component} -> {reason}")
        return 1
    print("菜单 component 与前端页面文件一致")
    return 0


if __name__ == "__main__":
    sys.exit(main())
