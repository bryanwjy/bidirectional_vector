
MKFILE_PATH := $(abspath $(lastword $(MAKEFILE_LIST)))
MKFILE_DIR := $(patsubst %/,%,$(dir $(MKFILE_PATH)))

CXX ?= c++

#TODO: Identify CXX_FAMILY
COMPILER_ID := $(shell $(CXX) --version | head -n1)
ifeq ($(findstring clang,$(COMPILER_ID)),clang)
  CXX_FAMILY := clang
else ifneq ($(findstring GCC,$(COMPILER_ID)),)
  CXX_FAMILY := gcc
else
  $(error Unknown compiler: $(COMPILER_ID))
endif

ROOT_DIR := $(MKFILE_DIR)
OUTPUT_DIR ?= $(ROOT_DIR)/build

INTERMEDIATE_DIR := $(OUTPUT_DIR)/obj
TEST_ROOT := $(ROOT_DIR)/test
TOOLS_DIR := $(ROOT_DIR)/tools

TEST_SRCS := $(shell find $(TEST_ROOT) -name '*.pass.cpp')
TEST_SUBDIRS := $(shell find $(TEST_ROOT) -type d)
ifneq ($(filter -std=%,$(CXXFLAGS)),)
# already has -std= → do nothing
else
CXXFLAGS += -std=c++20
endif

CPPFLAGS += -I$(ROOT_DIR)/include -I$(ROOT_DIR)/test/support
BUILD_SUBDIRS := $(patsubst $(TEST_ROOT)/%,%,$(TEST_SUBDIRS))
BUILD_OBJECTS := $(addsuffix .o, $(TEST_SRCS:$(TEST_ROOT)/%=%))
DEPENDENCIES := $(BUILD_OBJECTS:.o=.d)

PASS_OBJECTS := $(filter-out %.compile.pass.cpp.o,$(BUILD_OBJECTS))
PASS_EXES := $(patsubst %.cpp.o,%,$(PASS_OBJECTS))
COMPILE_OBJECTS := $(patsubst %.cpp.o,%,$(filter %.compile.pass.cpp.o,$(BUILD_OBJECTS)))
PREPROCESS_OBJECTS := $(addsuffix .i, $(TEST_SRCS:$(TEST_ROOT)/%=%))
JDIR_TARGETS := $(addprefix $(INTERMEDIATE_DIR)/, $(patsubst %.o,%.jdir,$(BUILD_OBJECTS)))
TRSP_TARGETS := $(addprefix $(INTERMEDIATE_DIR)/, $(patsubst %.o,%.trsp,$(BUILD_OBJECTS)))
JCMD_TARGETS := $(addprefix $(INTERMEDIATE_DIR)/, $(patsubst %.o,%.jcmd,$(BUILD_OBJECTS)))
ENV_STAMP := $(OUTPUT_DIR)/env.stamp
COMPILE_STAMP := $(OUTPUT_DIR)/compile.command
LINK_STAMP := $(OUTPUT_DIR)/link.command

define subdir_to_crc
$(patsubst $(TEST_ROOT)/%.cpp,$(OUTPUT_DIR)/%.crc,$(wildcard $(TEST_ROOT)/$(1)/*.pass.cpp)) \
$(patsubst $(TEST_ROOT)/%.cpp,$(OUTPUT_DIR)/%.crc,$(wildcard $(TEST_ROOT)/$(1)/**/*.pass.cpp))
endef

define replace_if_different
@mkdir -p '$(@D)'
@tmpfile=$$(mktemp); \
$(1) > "$$tmpfile"; \
if ! cmp -s "$$tmpfile" "$@"; then \
    mv "$$tmpfile" "$@"; \
else \
    rm "$$tmpfile"; \
fi
endef

.PHONY: all clean run compile print $(BUILD_SUBDIRS) $(PASS_EXES) \
$(BUILD_OBJECTS) $(PREPROCESS_OBJECTS) compile.command link.command FORCE

.PRECIOUS: $(TRSP_TARGETS) $(addprefix $(OUTPUT_DIR)/,$(PASS_EXES))

all: run
	@

run: $(PASS_EXES) $(COMPILE_OBJECTS) $(OUTPUT_DIR)/compile_commands.json $(INTERMEDIATE_DIR)/candidate_flags.txt
	@

compile: $(BUILD_OBJECTS)
	@

print:
	@echo $(BUILD_OBJECTS)

$(ENV_STAMP): FORCE
	$(call replace_if_different, printf "%s\n" \
	  "CXX=$(CXX)" \
	  "CPPFLAGS=$(CPPFLAGS)" \
	  "CXXFLAGS=$(CXXFLAGS)" \
	  "LDFLAGS=$(LDFLAGS)" \
	  "LDLIBS=$(LDLIBS)")

$(COMPILE_STAMP): makefile $(ENV_STAMP)
	@echo "$(CXX) $(CPPFLAGS) $(CXXFLAGS)" > $@

$(LINK_STAMP): makefile $(ENV_STAMP)
	@echo "$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $(LDLIBS)" > $@

compile.command: $(OUTPUT_DIR)/compile.command
	@cat $<

link.command: $(OUTPUT_DIR)/link.command
	@cat $<

$(COMPILE_OBJECTS):%: $(INTERMEDIATE_DIR)/%.cpp.o
	@

$(PASS_EXES):%: $(OUTPUT_DIR)/%.crc
	@

.SECONDEXPANSION:
$(BUILD_SUBDIRS):%: $$(call subdir_to_crc,%)
	@

$(OUTPUT_DIR)/%.compile.pass.crc: $(INTERMEDIATE_DIR)/%.compile.pass.cpp.o
	@

$(INTERMEDIATE_DIR)/%.compile.pass.cpp.o: $(TEST_ROOT)/%.compile.pass.cpp $(INTERMEDIATE_DIR)/%.compile.pass.cpp.trsp $(COMPILE_STAMP)
	@mkdir -p '$(@D)'
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -MF '$(@:.o=.d)' -MT '$@' -c $< -o '$@' @$(@:.o=.trsp) && \
	echo "\033[0;34mCOMPILE\033[0m $(patsubst $(INTERMEDIATE_DIR)/%,%,$@): \033[0;32mSUCCESS\033[0m"  || \
	{ echo "\033[0;34mCOMPILE\033[0m $(patsubst $(INTERMEDIATE_DIR)/%,%,$@): \033[0;31mFAILED\033[0m"; exit 1; }

$(OUTPUT_DIR)/%.pass.crc: $(OUTPUT_DIR)/%.pass
	@$< && echo "\033[0;34mTEST\033[0m $(patsubst $(OUTPUT_DIR)/%,%,$<): \033[0;32mSUCCESS\033[0m" && \
	cksum $< > $@ || { echo "TEST $(OUTPUT_DIR)/%,%,$<): \033[0;31mFAILED\033[0m" && rm -f $@; exit 1; }

$(OUTPUT_DIR)/%.pass: $(INTERMEDIATE_DIR)/%.pass.cpp.o $(LINK_STAMP)
	@mkdir -p '$(@D)'
	@echo "Building test" $(patsubst $(OUTPUT_DIR)/%,%,$@)
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

$(BUILD_OBJECTS):%.cpp.o: $(INTERMEDIATE_DIR)/%.cpp.o
	@

$(INTERMEDIATE_DIR)/%.pass.cpp.o: $(TEST_ROOT)/%.pass.cpp $(INTERMEDIATE_DIR)/%.pass.cpp.trsp $(COMPILE_STAMP)
	@mkdir -p '$(@D)'
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -MF '$(@:.o=.d)' -MT '$@' -c $< -o '$@' @$(@:.o=.trsp)

$(PREPROCESS_OBJECTS):%.cpp.i: $(INTERMEDIATE_DIR)/%.cpp.i
	@

$(INTERMEDIATE_DIR)/%.pass.cpp.i: $(TEST_ROOT)/%.pass.cpp $(COMPILE_STAMP)
	@mkdir -p '$(@D)'
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -MF '$(@:.i=.d)' -MT '$@' -E $< -o '$@'

-include $(addprefix $(INTERMEDIATE_DIR)/,$(DEPENDENCIES))

$(OUTPUT_DIR)/compile_commands.json: $(JCMD_TARGETS)
	@jq -s '.' $^ > $@

$(INTERMEDIATE_DIR)/%.cpp.jcmd: $(OUTPUT_DIR)/compile.command $(TOOLS_DIR)/generate-jcmd.jq
	@jq -f $(TOOLS_DIR)/generate-jcmd.jq -n \
	--arg directory '$(OUTPUT_DIR)' \
	--arg command '$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $(TEST_ROOT)/$*.cpp -o $*.cpp.o' \
	--arg file '$(TEST_ROOT)/$*.cpp' \
	--arg output '$(@:.jcmd=.o)' > $@

$(INTERMEDIATE_DIR)/%.pass.cpp.jdir: $(TEST_ROOT)/%.pass.cpp $(TOOLS_DIR)/directives.awk $(COMPILE_STAMP)
	$(call replace_if_different, $(TOOLS_DIR)/directives.awk -v family=$(CXX_FAMILY) $<)

$(INTERMEDIATE_DIR)/candidate_flags.txt: $(JDIR_TARGETS)
	@jq -r '.[] | .["compile-flags"] // [] | .[]' $^ | sort -u > $@

$(INTERMEDIATE_DIR)/%.pass.cpp.trsp: $(INTERMEDIATE_DIR)/%.pass.cpp.jdir $(INTERMEDIATE_DIR)/supported_flags.txt
	$(call replace_if_different, (jq -r '.[] | .["compile-flags"] // [] | .[]' $< | grep -Fxf $(INTERMEDIATE_DIR)/supported_flags.txt - || true))

$(INTERMEDIATE_DIR)/supported_flags.txt: $(INTERMEDIATE_DIR)/candidate_flags.txt
	@mkdir -p $(INTERMEDIATE_DIR)/probe
	@awk '{print $$0 > ("$(INTERMEDIATE_DIR)/probe/" NR ".ptrn")}' $<
	@$(MAKE) --no-print-directory parallel_probes && cp $(INTERMEDIATE_DIR)/probe/supported_flags.txt $(INTERMEDIATE_DIR)/supported_flags.txt


ifeq ($(MAKECMDGOALS),parallel_probes)
# Generate a list of 'valid' targets based on the 'ptrn' files we just created
PTRNS  := $(wildcard $(INTERMEDIATE_DIR)/probe/*.ptrn)
VALIDS := $(patsubst %.ptrn,%.valid,$(PTRNS))

parallel_probes: $(INTERMEDIATE_DIR)/probe/supported_flags.txt
	@

$(INTERMEDIATE_DIR)/probe/supported_flags.txt: $(VALIDS)
	@cat $(INTERMEDIATE_DIR)/probe/*.valid > $@ 2>/dev/null || true

$(INTERMEDIATE_DIR)/probe/%.valid: $(INTERMEDIATE_DIR)/probe/%.ptrn $(COMPILE_STAMP)
	@if echo "int main(){}" | $(CXX) -fsyntax-only @$< -x c++ - -o /dev/null >/dev/null 2>&1; then \
		cp $< $@; \
	else \
		touch $@; \
	fi
endif

clean:
	@find $(INTERMEDIATE_DIR) -name '*.i' -type f -delete
	@find $(INTERMEDIATE_DIR) -name '*.o' -type f -delete
	@find $(INTERMEDIATE_DIR) -name '*.d' -type f -delete
	@find $(INTERMEDIATE_DIR) -name '*.jdir' -type f -delete
	@find $(INTERMEDIATE_DIR) -name '*.prep.cpp' -delete
	@find $(OUTPUT_DIR) -name '*.crc' -delete
	@find $(OUTPUT_DIR) -name '*.pass' -type f -delete
