# Проверка сборки Master of Creation

## Сборка

Из распакованных исходников в каталоге с CMakeLists.txt выполните команды ниже. Вам понадобятся компиляторы C и C++20, CMake от 3.18 и SDL2 от 2.0.22. В macOS нужны инструменты разработчика и пакеты cmake, sdl2. В Windows используйте vcpkg и SDL2 для x64. При многоконфигурационной сборке укажите --config Release для сборки и -C Release для тестов. В Windows для среды тестов может требоваться SDL2.dll в PATH.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 3
ctest --test-dir build --output-on-failure
./build/AshenCrowns
```

OpenGL включается аргументом --opengl. Обычный запуск оставляет SDL2. Для установки поверх 2.5 закройте игру и из папки распакованного обновления запустите bash update.command /путь/к/исходникам/2.5. Скрипт проверяет версию, копирует заменяемые файлы в соседнюю резервную папку, устанавливает обновление, собирает и тестирует. Опция --test-only вторым аргументом отключает запуск игры, но устанавливает файлы. Сохраните собственные правки до установки.

## Контрольные сценарии

```sh
python3 tools/editor_check.py /path/to/chromium /tmp/editor26
cd build
./check_studio ../tests/legend24.json
./check_century 847 0 rider 100
./check_century 847 0 rider 300
./check_century 847 0 rider 500 roundtrip
./check_century 847 0 rider 500 roundtrip mods/valley.json
```

Браузерный тест требует Python и Playwright. Используйте пустую папку вывода. Тест работает на локальном файле и сверяет пример по байтам. Числа задают seed, индекс правителя и срок. Режим rider дважды за год пытается пройти турнир. При поражении возврат 2 означает досрочный исход. В классическом roundtrip загрузка проверяется на независимой копии. В режиме с JSON игра продолжается на восстановленном состоянии. Проводите прогоны roundtrip по одному из-за общего имени временного файла.

## Кадры и видео

Пример команд Linux с установленной SDL2. Обе версии нужно собрать в отдельных каталогах одинаковыми флагами. Команды выполняются из корня соответствующих исходников.

```sh
for tool in water_check ride_check trailer; do
  g++ -O2 -DNDEBUG -std=c++20 -Ivendor -Ivendor/SDL2 -Isrc "tools/$tool.cpp" build/libsim.a -pthread -l:libSDL2-2.0.so.0 -o "build/$tool"
done
cd build
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./water_check 100
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./water_check 100 gl
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./ride_check
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./trailer | ffmpeg -f rawvideo -pix_fmt bgra -r 21 -s 1440x930 -i - -c:v libx264 -pix_fmt yuv420p film.mp4
ffmpeg -i film.mp4 -f s16le -ar 22050 -ac 2 -i movie26.raw -c:v copy -c:a aac preview.mp4
```

Для съёмки оставьте в mods два штатных файла. Сценарий воспроизводит клики и команды, пишет изображение SDL и отдельный звук микшера. Запись идёт с фиксированным шагом. Частота видео не измеряет скорость рендеринга. Для парного сравнения запустите из корня проекта следующую команду с настоящим путём к другой сборке.

```sh
python3 tools/compare_frames.py --before /path/to/2.5/build/water_check --after build/water_check --runs 3 --offscreen --output paired.txt
```

Сборка Windows в комплекте создана кросс-компилятором Zig 0.13.0 для x86_64-windows-gnu с SDL2. Для проверки на устройстве используйте новую папку и сперва сделайте копию слотов. Проверьте запуск без OpenGL и с ним, выход через Esc, смену языка, F9, оба выбора F10, музыку, сохранение, выход и последующую загрузку без исходного JSON. Дистрибутив не подписан.

Утилита modcheck принимает путь к одному миру и необязательные пути к патчам в порядке применения. После сборки запустите `./build/modcheck mods/valley.json mods/fleet.json`. Код возврата 0 означает успешную компиляцию стека. Правила применяются те же, что в меню F9. Экономический баланс и выполнимость задач требуют отдельной проверки.
