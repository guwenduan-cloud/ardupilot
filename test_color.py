import sys
sys.path.insert(0, 'modules/waf')

from waflib import Logs, Context

# 测试各种日志级别
Logs.info("信息消息 - 应该是绿色")
Logs.warn("警告消息 - 应该是黄色")
Logs.error("错误消息 - 应该是红色")
Logs.debug("调试消息 - 应该是灰色")

# 测试配置输出的颜色
ctx = Context.Context()
print("配置测试完成")
