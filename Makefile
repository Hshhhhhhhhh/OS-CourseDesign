BASIC_DIRS    := basic/01-scheduling basic/02-memory basic/03-sync basic/04-filesystem
ADVANCED_DIRS := advanced

.PHONY: all basic advanced clean test help report $(BASIC_DIRS) $(ADVANCED_DIRS)

all: basic advanced

basic: $(BASIC_DIRS)

advanced: $(ADVANCED_DIRS)

$(BASIC_DIRS):
	@echo "==> Building $@"
	@$(MAKE) -C $@

$(ADVANCED_DIRS):
	@echo "==> Building $@"
	@$(MAKE) -C $@

clean:
	@for d in $(BASIC_DIRS) $(ADVANCED_DIRS); do \
		echo "==> Cleaning $$d"; \
		$(MAKE) -C $$d clean 2>/dev/null || true; \
	done
	@rm -f report/*.html report/*.pdf

test:
	@for d in $(BASIC_DIRS) $(ADVANCED_DIRS); do \
		echo "==> Testing $$d"; \
		$(MAKE) -C $$d test 2>/dev/null || true; \
	done

report:
	@echo "==> 构建报告 (Markdown -> HTML/PDF)"
	@python3 report/build_report.py

help:
	@echo "OS 课程设计 - 构建系统"
	@echo ""
	@echo "目标:"
	@echo "  make / make all   - 构建全部模块"
	@echo "  make basic        - 仅构建基础部分（4 个模块）"
	@echo "  make advanced     - 仅构建扩展部分"
	@echo "  make report       - 把 Markdown 报告转为 HTML 与 PDF"
	@echo "  make clean        - 清理所有构建产物"
	@echo "  make test         - 运行所有测试"
	@echo "  make help         - 显示本帮助"
