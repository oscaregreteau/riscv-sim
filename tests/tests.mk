# Official riscv-tests (rv32ui) run on the simulator: make test

# First RISC-V toolchain found; override with: make test CROSS=riscv64-elf-
CROSS ?= $(shell for p in riscv64-unknown-elf- riscv64-elf- riscv64-linux-gnu-; do \
	command -v $${p}gcc >/dev/null && echo $$p && break; done)

ISA_DIR   = riscv-tests/isa
TEST_DIR  = $(BUILD_DIR)/tests

# fence_i needs the Zifencei extension, which is not implemented
SKIP = fence_i

TESTS = $(filter-out $(SKIP),$(basename $(notdir $(wildcard $(ISA_DIR)/rv32ui/*.S))))
MTESTS = $(basename $(notdir $(wildcard $(ISA_DIR)/rv32um/*.S)))
BINS  = $(TESTS:%=$(TEST_DIR)/%.bin) $(MTESTS:%=$(TEST_DIR)/%.bin)

TEST_FLAGS = -march=rv32im -mabi=ilp32 -nostdlib -nostartfiles -static \
	-mno-relax -Wl,--no-relax -Wl,--build-id=none \
	-Itests/env -I$(ISA_DIR)/macros/scalar -Ttests/env/link.ld

.PHONY: test check-tests

check-tests:
	@test -n "$(TESTS)" || { echo "riscv-tests is empty: git submodule update --init"; exit 1; }
	@test -n "$(CROSS)" || { echo "no RISC-V toolchain found"; exit 1; }

$(TEST_DIR)/%.elf: $(ISA_DIR)/rv32ui/%.S $(ISA_DIR)/rv64ui/%.S tests/env/riscv_test.h tests/env/link.ld | $(TEST_DIR)
	$(CROSS)gcc $(TEST_FLAGS) $< -o $@

$(TEST_DIR)/%.elf: $(ISA_DIR)/rv32um/%.S $(ISA_DIR)/rv64um/%.S tests/env/riscv_test.h tests/env/link.ld | $(TEST_DIR)
	$(CROSS)gcc $(TEST_FLAGS) $< -o $@

$(TEST_DIR)/%.bin: $(TEST_DIR)/%.elf
	$(CROSS)objcopy -O binary $< $@

$(TEST_DIR):
	mkdir -p $@

test: check-tests $(TARGET) $(BINS)
	@pass=0; fail=0; \
		for t in $(TESTS) $(MTESTS); do \
		if out=$$(./$(TARGET) $(TEST_DIR)/$$t.bin 2>&1); then \
			pass=$$((pass+1)); echo "PASS $$t"; \
		else \
			fail=$$((fail+1)); echo "FAIL $$t: $$out"; \
		fi; \
	done; \
	echo "$$pass passed, $$fail failed"; \
	test $$fail -eq 0

# keep the .elf files, useful with objdump when a test fails
.SECONDARY: $(BINS:.bin=.elf)
