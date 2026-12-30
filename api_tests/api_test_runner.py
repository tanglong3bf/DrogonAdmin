import pytest
import requests
import yaml
import json
import base64
from jsonpath_ng import parse
from pathlib import Path
import psycopg2
from psycopg2 import OperationalError
from jsonschema import validate, ValidationError, RefResolver
import redis
import re
from typing import Any, Dict

"""
PG 配置
"""
PG_CONFIG = {
    "host": "localhost",
    "user": "admin",
    "password": "123456",
    "dbname": "da_test_db",
    "port": 5432
}

"""
Redis 配置
"""
REDIS_CONFIG = {
    "host": "127.0.0.1",
    "port": 6379,
    "db": 0
}

# 验证码接口地址
CAPTCHA_URL = "http://localhost:8000/captcha"


def load_schema(yaml_path):
    """
    # 读取 YAML 结构定义
    """
    with open(yaml_path, "r", encoding="utf-8") as f:
        return yaml.safe_load(f)


def validate_schema(data, schema, full_schema=None):
    """
    使用标准 jsonschema 库进行校验，支持外部 definitions
    """
    try:
        if full_schema:
            # 创建一个解析器，使用完整 schema 作为引用上下文
            resolver = RefResolver.from_schema(full_schema)
            validate(instance=data, schema=schema, resolver=resolver)
        else:
            validate(instance=data, schema=schema)
    except ValidationError as e:
        error_path = " -> ".join(map(str, e.path))
        assert False, f"Schema 校验失败：路径 [{error_path}]，错误：{e.message}"


def read_yaml(yaml_path):
    """
    读取 YAML 测试用例文件
    :param yaml_path: YAML 文件相对路径
    :return: 测试用例列表（可直接用于 pytest 参数化）
    """
    try:
        with open(yaml_path, 'r', encoding='utf-8') as f:
            # 加载 YAML
            data = yaml.safe_load(f)

        if not isinstance(data, dict):
            raise ValueError("YAML 文件内容必须是一个字典")
        return data
    except Exception as e:
        raise RuntimeError(f"YAML 读取失败：{e}")


def execute_sql(sql: str):
    """
    执行单段SQL
    """
    conn = None
    cursor = None
    try:
        conn = psycopg2.connect(**PG_CONFIG)
        cursor = conn.cursor()
        cursor.execute(sql)
        conn.commit()
    except OperationalError:
        raise RuntimeError("数据库连接失败，请检查配置")
    except Exception as e:
        raise RuntimeError(f"SQL执行失败：{e}")
    finally:
        # 确保连接关闭，防止泄露
        if cursor:
            cursor.close()
        if conn:
            conn.close()


def run_sql_file(sql_file: str):
    """
    执行SQL文件
    """
    sql_path = Path(__file__).parent / "sql" / sql_file
    execute_sql(sql_path.read_text(encoding="utf-8"))


def invalidate_dept_cache(headers: Dict[str, str]):
    """后端部门进程缓存失效"""
    try:
        resp = requests.post(
            "http://localhost:8000/test/cache/dept/invalidate",
            headers=headers,
            timeout=5,
        )
    except requests.RequestException as e:
        pytest.fail(f"调用部门缓存失效接口失败：{e}")
    if resp.status_code != 204:
        pytest.fail(
            "部门缓存失效接口返回 "
            f"HTTP {resp.status_code}：{resp.text[:500]}"
        )


@pytest.fixture(scope="session", autouse=True)
def init_db_schema():
    """
    会话开始前检查 DB、Redis 和后端是否可用，并重建表结构。
    每个用例通过自己的 SQL 准备数据。
    """
    db_name = PG_CONFIG["dbname"]
    if not db_name.endswith("_test_db"):
        pytest.exit(
            f"预检失败：拒绝在非测试数据库 {db_name} 上重建表结构；"
            "数据库名必须以 _test_db 结尾",
            1,
        )

    try:
        conn = psycopg2.connect(**PG_CONFIG)
        conn.close()
    except OperationalError as e:
        pytest.exit(f"预检失败：无法连接测试数据库 da_test_db：{e}", 1)

    try:
        redis.Redis(**REDIS_CONFIG).ping()
    except redis.RedisError as e:
        pytest.exit(f"预检失败：无法连接 Redis：{e}", 1)

    try:
        requests.get(CAPTCHA_URL, timeout=5)
    except requests.RequestException as e:
        pytest.exit(f"预检失败：后端 http://localhost:8000 不可达：{e}", 1)

    run_sql_file("schema.sql")


def fetch_captcha():
    """
    获取图形验证码，并将结果存入全局变量池：
    1. 请求验证码接口，携带上一次的验证码id（old_captcha_id，后端会自动删除旧验证码，首次为空）
    2. 从响应头 x-captcha-id 中取出本次验证码的id
    3. 根据验证码id读取redis中存储的验证码内容（key格式：captcha:{id}）
    存入变量：captcha_id、captcha_text
    """
    resp = requests.get(CAPTCHA_URL, params={
        "old_captcha_id": var_pool.get("captcha_id", "")
    })
    assert resp.status_code == 200, f"获取验证码失败，状态码：{resp.status_code}"

    captcha_id = resp.headers.get("x-captcha-id")
    assert captcha_id, "验证码接口响应头中缺少 x-captcha-id"

    try:
        redis_client = redis.Redis(**REDIS_CONFIG, decode_responses=True)
        captcha_text = redis_client.get(f"captcha:{captcha_id}")
    except Exception as e:
        raise RuntimeError(f"读取redis中的验证码失败：{e}")
    assert captcha_text, f"redis中不存在验证码 captcha:{captcha_id}，可能已过期"

    var_pool["captcha_id"] = captcha_id
    var_pool["captcha_text"] = captcha_text


def parse_set_cookie(header_value: str) -> Dict[str, str]:
    """
    从 Set-Cookie 响应头中提取 cookie 名和值
    """
    cookies = {}
    for part in header_value.split(","):
        segments = [seg.strip() for seg in part.split(";")]
        if segments and "=" in segments[0]:
            name, _, value = segments[0].partition("=")
            cookies[name.strip()] = value.strip()
    return cookies


# 变量占位符正则：匹配 ${变量名} 格式
_VAR_PATTERN = re.compile(r"\$\{(\w+)\}")

# 全局变量池（存储 extract 提取的变量，后续替换使用）
var_pool: Dict[str, Any] = {}


def load_cors_allow_origin() -> str:
    """
    读取 backend 配置中 custom_config.allowOrigin 首项，
    供 CORS 契约用例使用
    """
    backend_dir = Path(__file__).parent.parent / "backend"
    cfg_path = backend_dir / "build" / "config.json"
    if not cfg_path.exists():
        cfg_path = backend_dir / "config.json"
    text = cfg_path.read_text(encoding="utf-8")
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    try:
        config = json.loads(text)
    except json.JSONDecodeError as e:
        raise RuntimeError(f"解析 {cfg_path} 失败：{e}")
    origins = config.get("custom_config", {}).get("allowOrigin", [])
    if not origins:
        raise RuntimeError(f"{cfg_path} 中 custom_config.allowOrigin 为空")
    return origins[0]


# CORS 契约用例的白名单来源
var_pool["cors_allow_origin"] = load_cors_allow_origin()


def replace_vars(data: Any, pool: Dict[str, Any]) -> Any:
    """
    递归替换数据中的 ${变量名} 占位符
    支持 dict、list、str 三种可嵌套类型，其他类型直接返回
    """
    if isinstance(data, dict):
        return {key: replace_vars(value, pool) for key, value in data.items()}
    elif isinstance(data, list):
        return [replace_vars(item, pool) for item in data]
    elif isinstance(data, str):
        def _substitute(match: re.Match[str]) -> str:
            var_name = match.group(1)
            if var_name not in pool:
                raise RuntimeError(
                    f"变量 [{var_name}] 未定义，请确保前置用例已通过 extract 提取该变量"
                )
            return str(pool[var_name])
        return _VAR_PATTERN.sub(_substitute, data)
    else:
        # 数字、布尔、None 等非字符串类型直接返回
        return data


USE_HEALTH = True        # 是否使用 health 模块用例（健康检查）
USE_AUTH = True          # 是否使用 auth 模块用例
USE_DEPT = True          # 是否使用 dept 模块用例
USE_ROLE = True          # 是否使用 role 模块用例
USE_USER = True          # 是否使用 user 模块用例
USE_USER_CENTER = True   # 是否使用 user_center 模块用例
USE_MODULE = True        # 是否使用 module 模块用例
USE_MENU = True          # 是否使用 menu 模块用例
USE_PERMISSION = True    # 是否使用 permission 模块用例
USE_CONTRACT = True      # 是否使用 contract 模块用例（响应契约）


module_configs = [
    ("cases/health_test_case.yaml", "health_cases", USE_HEALTH),
    ("cases/auth_test_case.yaml", "auth_cases", USE_AUTH),
    ("cases/dept_test_case.yaml", "dept_cases", USE_DEPT),
    ("cases/role_test_case.yaml", "role_cases", USE_ROLE),
    ("cases/user_test_case.yaml", "user_cases", USE_USER),
    ("cases/user_center_test_case.yaml", "user_center_cases", USE_USER_CENTER),
    ("cases/module_test_case.yaml", "module_cases", USE_MODULE),
    ("cases/menu_test_case.yaml", "menu_cases", USE_MENU),
    ("cases/permission_test_case.yaml", "permission_cases", USE_PERMISSION),
    ("cases/contract_test_case.yaml", "contract_cases", USE_CONTRACT),
]


all_cases = []       # 存放所有启用的测试用例数据
case_names = []      # 存放所有用例的展示名

for file_path, case_key, enabled in module_configs:
    if enabled:
        datas = read_yaml(file_path)
        current_cases = datas[case_key]
        all_cases.extend(current_cases)
        case_names.extend([case_item["name"] for case_item in current_cases])


@pytest.mark.parametrize("case_item", all_cases, ids=case_names)
def test_dept_cases(case_item):
    # 按用例显式声明准备数据；兼容原有的单个 sql_file。
    if "sql_file" in case_item:
        run_sql_file(case_item["sql_file"])
    for sql_file in case_item.get("sql_files", []):
        run_sql_file(sql_file)

    # 部分接口需要图形验证码（如登录），提前获取并存入变量池
    if case_item.get("need_captcha"):
        fetch_captcha()

    # 变量替换
    url = replace_vars(case_item["url"], var_pool)
    method = case_item["method"]

    need_token = case_item.get("need_token", True)
    # 根据字段判断是否需要token
    headers = {}
    # 如果没有标记「不需要auth」，则添加token（默认需要token）
    if need_token:
        if "access_token" not in var_pool:
            pytest.exit(
                "前置登录未成功，变量池中没有 access_token；"
                "请先修复 auth 模块的正常登录用例，避免后续用例级联失败",
                1,
            )
        headers['Authorization'] = 'Bearer ' + var_pool['access_token']

    # 通过测试接口使进程缓存失效。
    if case_item.get("invalidate_dept_cache"):
        invalidate_dept_cache(headers)

    # 可选：附带 refresh_token cookie（用于 logout 等接口）
    if case_item.get("with_cookie_refresh"):
        rt = var_pool.get("refresh_token")
        if not rt:
            raise RuntimeError(
                "请求需要 refresh_token cookie，但变量池中不存在，请确保前置登录用例已提取")
        headers['Cookie'] = f"refresh_token={rt}"

    params = replace_vars(case_item.get("params", {}), var_pool)
    req_json = replace_vars(case_item.get("json", {}), var_pool)

    # 可选：用例自定义请求头
    headers.update(replace_vars(case_item.get("req_headers", {}), var_pool))

    # 发起请求；files 与 json 互斥
    files_spec = case_item.get("files")
    if files_spec:
        files = {
            name: (spec["filename"],
                   base64.b64decode(spec["content_base64"]),
                   spec.get("content_type"))
            for name, spec in files_spec.items()
        }
        resp = requests.request(
            url=url,
            method=method,
            headers=headers,
            params=params,
            files=files,
        )
    else:
        resp = requests.request(
            url=url,
            method=method,
            headers=headers,
            params=params,
            json=req_json
        )

    # 检查响应状态码
    assert resp.status_code == case_item["expect"]["status_code"]

    # 响应头断言：$nonempty 存在且非空，$absent 不存在，其余为精确匹配
    if "headers" in case_item["expect"]:
        for name, expect_value in replace_vars(
                case_item["expect"]["headers"], var_pool).items():
            actual = resp.headers.get(name, "")
            if expect_value == "$nonempty":
                assert actual, f"响应头 [{name}] 应存在且非空"
            elif expect_value == "$absent":
                assert not actual, f"响应头 [{name}] 不应存在，实际：{actual}"
            else:
                assert actual == expect_value, f"响应头 [{name}] 断言失败！预期：{
                    expect_value}，实际：{actual}"

    # json响应体
    res_json = None
    # 仅在需要检查json或提取变量时才获取响应体
    if case_item.get("validate_schema") or "assert_jsonpath" in case_item["expect"] or "extract" in case_item:
        try:
            res_json = resp.json()
        except Exception:
            assert False, "响应体不是合法JSON格式"

    # 根据schema检查响应体
    if "validate_schema" in case_item and case_item["validate_schema"]:
        schema_file = case_item.get("validate_schema")
        if schema_file:
            full_schema = load_schema("schemas/" + schema_file)
            if isinstance(full_schema, dict):
                validate_schema(res_json, full_schema, full_schema)

    # 根据jsonpath检查响应体
    if "assert_jsonpath" in case_item["expect"]:
        for key, expect_value in case_item["expect"]["assert_jsonpath"].items():
            # 单独处理长度检查
            if key.startswith("len:"):
                json_path = key.replace("len:", "")
                expr = parse(json_path)
                actual_value = [match.value for match in expr.find(res_json)]
                real_array = actual_value[0] if actual_value else []
                assert len(real_array) == expect_value, f"长度断言失败！路径：{
                    json_path}，预期长度：{expect_value}，实际长度：{len(real_array)}"
            # 标准的jsonpath检查
            else:
                expr = parse(key)
                actual_value = [match.value for match in expr.find(res_json)]
                actual_value = actual_value[0] if actual_value else actual_value

                support_ops = ("lt ", "gt ", "le ", "ge ", "eq ")
                # 单独处理支持比较运算的断言，格式示例： "gt 10" 表示实际值应该大于10
                if isinstance(expect_value, str) and expect_value.startswith(support_ops):
                    op, val_str = expect_value.split(maxsplit=1)
                    try:
                        val = float(val_str)
                    except ValueError:
                        raise AssertionError(
                            f"字段 {key} 比较的值必须是数字，传入：{val_str}")

                    if not isinstance(actual_value, (int, float)):
                        raise AssertionError(
                            f"字段 {key} 不是数字，无法比较，实际：{actual_value}")

                    if op == "lt":
                        assert actual_value < val, f"断言失败：{
                            key} 应小于 {val}，实际 {actual_value}"
                    elif op == "gt":
                        assert actual_value > val, f"断言失败：{
                            key} 应大于 {val}，实际 {actual_value}"
                    elif op == "le":
                        assert actual_value <= val, f"断言失败：{
                            key} 应小于等于 {val}，实际 {actual_value}"
                    elif op == "ge":
                        assert actual_value >= val, f"断言失败：{
                            key} 应大于等于 {val}，实际 {actual_value}"
                    elif op == "eq":
                        assert actual_value == val, f"断言失败：{
                            key} 应等于 {val}，实际 {actual_value}"
                else:
                    assert actual_value == expect_value, f"业务断言失败！字段：{
                        key}，预期：{expect_value}，实际：{actual_value}"

    # 8. 提取变量存入全局变量池
    if "extract" in case_item:
        if res_json is None:
            raise RuntimeError("无法提取变量：响应体不是合法JSON格式")
        for var_name, json_path in case_item["extract"].items():
            expr = parse(json_path)
            matches = [match.value for match in expr.find(res_json)]
            if not matches:
                raise RuntimeError(f"提取变量 [{var_name}] 失败，路径 {
                                   json_path} 未匹配到数据")
            var_pool[var_name] = matches[0]

    # 9. 可选：从 Set-Cookie 响应头提取 cookie 存入变量池
    if "extract_cookie" in case_item:
        cookie_header = resp.headers.get("Set-Cookie", "")
        parsed_cookies = parse_set_cookie(cookie_header)
        for cookie_name in case_item["extract_cookie"]:
            if cookie_name not in parsed_cookies:
                raise RuntimeError(
                    f"提取 cookie [{cookie_name}] 失败：响应头中不存在")
            var_pool[cookie_name] = parsed_cookies[cookie_name]
