NVCC = nvcc
CC = gcc
CFLAGS = -O3 -Wall
NVCCFLAGS = -O3 -arch=sm_60
LIBS = -lcrypto -lssl

# Targets
TARGET_BASIC = bip38_cuda_bruteforce
TARGET_IMPROVED = bip38_improved
TARGET_DEMO = bip38_demo
TARGET_CPU = bip38_cpu_demo

# Sources
SOURCE_BASIC = bip38_cuda_bruteforce.cu
SOURCE_IMPROVED = bip38_improved.cu
SOURCE_DEMO = bip38_demo.cu
SOURCE_CPU = bip38_cpu_demo.c

# Default target
all: $(TARGET_CPU)

# Compile basic version (requires CUDA)
$(TARGET_BASIC): $(SOURCE_BASIC)
	$(NVCC) $(NVCCFLAGS) -o $(TARGET_BASIC) $(SOURCE_BASIC) $(LIBS)

# Compile improved version (requires CUDA)
$(TARGET_IMPROVED): $(SOURCE_IMPROVED)
	$(NVCC) $(NVCCFLAGS) -o $(TARGET_IMPROVED) $(SOURCE_IMPROVED) $(LIBS)

# Compile demo version (requires CUDA)
$(TARGET_DEMO): $(SOURCE_DEMO)
	$(NVCC) $(NVCCFLAGS) -o $(TARGET_DEMO) $(SOURCE_DEMO)

# Compile CPU version (no CUDA required)
$(TARGET_CPU): $(SOURCE_CPU)
	$(CC) $(CFLAGS) -o $(TARGET_CPU) $(SOURCE_CPU) $(LIBS)

# Clean build files
clean:
	rm -f $(TARGET_BASIC) $(TARGET_IMPROVED) $(TARGET_DEMO) $(TARGET_CPU) *.o

# Install dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install -y nvidia-cuda-toolkit libssl-dev

# Install CPU dependencies only
install-deps-cpu:
	sudo apt-get update
	sudo apt-get install -y libssl-dev

# Run different versions
run-basic: $(TARGET_BASIC)
	./$(TARGET_BASIC)

run-improved: $(TARGET_IMPROVED)
	./$(TARGET_IMPROVED)

run-demo: $(TARGET_DEMO)
	./$(TARGET_DEMO)

run-cpu: $(TARGET_CPU)
	./$(TARGET_CPU)

# Check CUDA installation
check-cuda:
	nvcc --version
	nvidia-smi

# Show help
help:
	@echo "Available targets:"
	@echo "  all              - Build CPU version (default)"
	@echo "  $(TARGET_BASIC)   - Build basic CUDA version"
	@echo "  $(TARGET_IMPROVED) - Build improved CUDA version"
	@echo "  $(TARGET_DEMO)    - Build demo CUDA version"
	@echo "  $(TARGET_CPU)     - Build CPU version"
	@echo "  clean            - Remove build files"
	@echo "  install-deps     - Install CUDA and OpenSSL dependencies"
	@echo "  install-deps-cpu - Install OpenSSL dependencies only"
	@echo "  run-basic        - Run basic CUDA version"
	@echo "  run-improved     - Run improved CUDA version"
	@echo "  run-demo         - Run demo CUDA version"
	@echo "  run-cpu          - Run CPU version"
	@echo "  check-cuda       - Check CUDA installation"
	@echo "  help             - Show this help"

.PHONY: all clean install-deps install-deps-cpu run-basic run-improved run-demo run-cpu check-cuda help