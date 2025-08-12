# Установка и настройка для Windows 11

## Требования

### Системные требования
- **ОС**: Windows 11 (или Windows 10)
- **Visual Studio**: 2022 или 2025
- **CUDA Toolkit**: 12.9
- **OpenSSL**: 3.x
- **NVIDIA GPU**: с поддержкой CUDA (для CUDA версий)

### Минимальные требования к железу
- **CPU**: Intel i5 или AMD Ryzen 5 (для CPU версии)
- **RAM**: 8 GB
- **GPU**: NVIDIA GTX 1060 или выше (для CUDA версий)
- **Место на диске**: 10 GB

## Пошаговая установка

### 1. Установка Visual Studio 2025

1. Скачайте Visual Studio 2025 Community с официального сайта Microsoft
2. Запустите установщик
3. Выберите следующие компоненты:
   - **Desktop development with C++**
   - **CUDA development tools** (если планируете использовать CUDA)
   - **Windows 11 SDK**
   - **CMake tools for Visual Studio**

### 2. Установка CUDA Toolkit 12.9

1. Скачайте CUDA Toolkit 12.9 с сайта NVIDIA
2. Запустите установщик
3. Выберите **Custom Installation**
4. Убедитесь, что выбраны:
   - **CUDA**
   - **CUDA Development**
   - **Visual Studio Integration**
5. Завершите установку

### 3. Установка OpenSSL

#### Вариант A: Через vcpkg (рекомендуется)
```cmd
# Установите vcpkg
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat

# Установите OpenSSL
.\vcpkg install openssl:x64-windows
.\vcpkg integrate install
```

#### Вариант B: Ручная установка
1. Скачайте OpenSSL для Windows с официального сайта
2. Распакуйте в `C:\OpenSSL`
3. Добавьте `C:\OpenSSL\bin` в PATH

### 4. Настройка проекта

1. Откройте `BIP38BruteForce.sln` в Visual Studio 2025
2. Настройте пути к библиотекам:

#### Настройка путей к OpenSSL
1. Правый клик на проект → **Properties**
2. **Configuration Properties** → **VC++ Directories**
3. Добавьте в **Include Directories**:
   ```
   C:\vcpkg\installed\x64-windows\include
   ```
4. Добавьте в **Library Directories**:
   ```
   C:\vcpkg\installed\x64-windows\lib
   ```

#### Настройка CUDA (для CUDA версий)
1. Убедитесь, что в проекте есть строка:
   ```xml
   <Import Project="$(VCTargetsPath)\BuildCustomizations\CUDA 12.9.targets" />
   ```
2. Проверьте, что CUDA Toolkit установлен в стандартную папку

## Компиляция

### Компиляция всех версий
1. Откройте `BIP38BruteForce.sln`
2. Выберите конфигурацию: **Release** и **x64**
3. **Build** → **Build Solution**

### Компиляция отдельных версий
- **BIP38CPU**: CPU версия (не требует CUDA)
- **BIP38Demo**: Демо CUDA версия
- **BIP38BruteForce**: Базовая CUDA версия
- **BIP38Improved**: Улучшенная CUDA версия

## Проверка установки

### Проверка CUDA
```cmd
nvcc --version
nvidia-smi
```

### Проверка OpenSSL
```cmd
openssl version
```

### Тестирование программы
1. Скомпилируйте CPU версию
2. Запустите `BIP38CPU.exe`
3. Должно появиться сообщение о начале поиска

## Устранение проблем

### Ошибка "CUDA targets not found"
1. Убедитесь, что CUDA Toolkit установлен
2. Проверьте путь в проекте: `CUDA 12.9.targets`
3. Перезапустите Visual Studio

### Ошибка "OpenSSL not found"
1. Проверьте установку OpenSSL
2. Убедитесь, что пути в проекте правильные
3. Проверьте переменную PATH

### Ошибка компиляции CUDA
1. Убедитесь, что установлен правильный CUDA Toolkit
2. Проверьте совместимость версий
3. Обновите драйверы NVIDIA

### Медленная работа
1. Для CUDA версий: убедитесь, что используется GPU
2. Для CPU версий: это нормально, программа демонстрационная

## Структура проекта

```
BIP38BruteForce/
├── BIP38BruteForce.sln          # Решение Visual Studio
├── BIP38BruteForce.vcxproj      # Проект базовой CUDA версии
├── BIP38Improved.vcxproj        # Проект улучшенной CUDA версии
├── BIP38Demo.vcxproj            # Проект демо CUDA версии
├── BIP38CPU.vcxproj             # Проект CPU версии
├── bip38_common.h               # Общий заголовочный файл
├── bip38_cuda_bruteforce.cu     # Базовая CUDA версия
├── bip38_improved.cu            # Улучшенная CUDA версия
├── bip38_demo.cu                # Демо CUDA версия
├── bip38_cpu_demo.c             # CPU версия
├── README_CUDA.md               # Документация
├── WINDOWS_SETUP.md             # Данный файл
└── RESULTS.md                   # Результаты анализа
```

## Рекомендации

### Для разработки
1. Используйте **Debug** конфигурацию для отладки
2. Используйте **Release** конфигурацию для тестирования производительности
3. Включите **IntelliSense** для лучшей поддержки CUDA

### Для производительности
1. Используйте **x64** платформу
2. Включите оптимизации в **Release** конфигурации
3. Для CUDA версий используйте современные GPU

### Для безопасности
⚠️ **ВАЖНО**: Программа предназначена только для образовательных целей. Не используйте для взлома чужих кошельков!

## Поддержка

При возникновении проблем:
1. Проверьте все зависимости
2. Убедитесь в правильности путей
3. Проверьте логи компиляции
4. Обратитесь к документации CUDA и OpenSSL