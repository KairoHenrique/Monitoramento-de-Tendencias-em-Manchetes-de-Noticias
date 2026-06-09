# Variáveis do compilador e de flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O3 -march=native -pthread -DNDEBUG \
           -funroll-loops -fomit-frame-pointer
INCLUDES = -I./include

# Diretórios
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build

# Arquivos fonte e objetos
SRCS = $(wildcard $(SRC_DIR)/*.cpp)
OBJS = $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))

# Nome do executável
TARGET = monitor

# Regra principal
all: $(BUILD_DIR) $(TARGET)

# Cria o executável
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

# Compilação dos arquivos fonte para objetos
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Cria o diretório de build se não existir
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Limpeza
clean:
	rm -f $(BUILD_DIR)/*.o $(TARGET)

# Comando para rodar com o arquivo padrao
run: all
	./$(TARGET)

.PHONY: all clean run
