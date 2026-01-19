import sys
sys.path.insert(0, 'modules/waf')

import waflib.Logs as Logs
import logging

# 强制重新初始化日志
Logs.log = logging.getLogger('waflib')
if not Logs.log.handlers:
    handler = logging.StreamHandler()
    # 启用颜色格式化
    formatter = logging.Formatter('%(message)s')
    handler.setFormatter(formatter)
    Logs.log.addHandler(handler)
    Logs.log.setLevel(logging.INFO)

# 启用颜色
Logs.enable_colors(1)

print("日志系统已修复，颜色应该恢复了")
