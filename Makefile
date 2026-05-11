BUILD_DIR = build
TARGET = csvreader

.PHONY: test clean

build_app: $(BUILD_DIR)
	@cmake --build $(BUILD_DIR)

$(BUILD_DIR):
	cmake -B $(BUILD_DIR)

test: build_app
	
	@echo "================================"
	@echo " RUNNING TESTS"
	@echo "================================"
	@PASSED=0; \
	TOTAL=14; \
	for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do \
		echo -n "Test $$i: "; \
		./build/$(TARGET) tests/input$$i.csv > out$$i.txt 2>/dev/null; \
		if diff out$$i.txt tests/output$$i.txt > /dev/null 2>&1; then \
			echo "✓ PASSED"; \
			PASSED=$$((PASSED + 1)); \
			rm -f out$$i.txt; \
		else \
			echo "✗ FAILED"; \
			rm -f out$$i.txt; \
			exit 1; \
		fi \
	done; \
	echo "================================"; \
	echo "Results: $$PASSED/$$TOTAL tests passed"; \
	echo "================================"
clean:
	@rm -rf $(BUILD_DIR)

