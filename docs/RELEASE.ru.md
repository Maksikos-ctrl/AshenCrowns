# Legends & Chronicles · проверка сборки

Исходный архив содержит проект C++20 с CMake. Игровая сборка использует SDL2. Для Linux и macOS подойдут команды из GAMEPLAY.ru.md. Перед распространением выполните чистую нативную сборку под каждую ОС и проверьте драйвер, звук, загрузку старого слота и разрешения на запись в каталог профиля. Публикация не выполнялась.

## Маршрут проверки

1. Распакуйте архив в чистую папку. Выполните `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, затем `cmake --build build --parallel 4` и `ctest --test-dir build --output-on-failure`.
2. Выполните из build команды `./check_legends ../tests/tides23.json` и `./check_century 847 0 rider 500 roundtrip`. Для 100 и 300 лет замените число лет. Масштабная серия и её исходы перечислены в BENCHMARK.ru.md.
3. Откройте F8, пройдите первую просьбу, начните историю, сохранитесь на клетке подземелья. После загрузки проверьте позицию и предметы. Сдайте заказ и экспортируйте HTML. Проверьте читаемость имён и реплик.
4. Повторите в режиме `--opengl` и в обычном режиме. Снова откройте карту, F3, F6 и F7. Пройдите один бой. Проверьте папку слотов при повторном сохранении.

## Воспроизведение дополнительных проверок в Linux

Выполняйте из корня проекта после сборки в каталоге build. В командах указан системный файл SDL2 из Linux-стенда. Для других систем замените флаг линковщика.

```bash
g++ -std=c++20 -O2 -DNDEBUG -pthread -Isrc -Ivendor -Ivendor/SDL2 tools/water_check.cpp build/libsim.a -l:libSDL2-2.0.so.0 -o build/water_check
for n in 10 25 50 100 0; do
  (cd build && SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./water_check "$n")
  (cd build && SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./water_check "$n" gl)
done
(cd build && ./check_maritime && ./check_passage ../tests/parliament22.json)
g++ -std=c++20 -O2 -pthread -Isrc -Ivendor tools/port_check.cpp build/libsim.a -o build/port_check
(cd build && ./port_check)
g++ -std=c++20 -O2 -DNDEBUG -pthread -Isrc -Ivendor -Ivendor/SDL2 tools/field_check.cpp build/libsim.a -l:libSDL2-2.0.so.0 -o build/field_check
g++ -std=c++20 -O2 -DNDEBUG -pthread -Isrc -Ivendor tools/arena_check.cpp build/libsim.a -o build/arena_check
(cd build && ./arena_check)
for n in 500 1000 2000 5000; do
  (cd build && SDL_VIDEODRIVER=dummy ./field_check "$n")
  (cd build && SDL_VIDEODRIVER=offscreen ./field_check "$n" gl)
done
for test in campaign_check display_check ride_check; do
  g++ -std=c++20 -O2 -pthread -Isrc -Ivendor -Ivendor/SDL2 "tools/$test.cpp" build/libsim.a -l:libSDL2-2.0.so.0 -o "build/$test" || exit 1
  (cd build && SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy "./$test") || exit 1
done
(cd build && SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./ride_check gl)
(cd build && ./check_century 847 0 rider 500 roundtrip)
```

Драйвер трейлера воспроизводит заранее заданные действия через игровой интерфейс. Для проверки боёв вызывает отдельные учения. Запись показывает выход в море, каюту, поселение, абордаж, два боя, шторм, совет и поездку по суше. Учения меняют эскорт и корпус, шторм вызывается установкой часов. Управление и камера задаются программно. Запускайте в отдельном каталоге сборки с данными, поскольку создаются файлы кадров и тестовые слоты.

```bash
g++ -std=c++20 -O1 -pthread -DNDEBUG -Isrc -Ivendor -Ivendor/SDL2 tools/trailer.cpp build/libsim.a -l:libSDL2-2.0.so.0 -o build/trailer
cd build
set -o pipefail
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./trailer | ffmpeg -y -f rawvideo -pix_fmt bgra -r 21 -s 1440x930 -i - -c:v libx264 -preset veryfast -crf 18 -pix_fmt yuv420p film.mp4
ffmpeg -y -i film.mp4 -f s16le -ar 22050 -ac 2 -i movie25.raw -c:v copy -c:a aac -b:a 128k -movflags +faststart preview.mp4
```

## Дополнительная проверка книги

Команды выполняются из корня исходников после сборки. Тест каталога использует стандартную библиотеку Python 3. Долгий сценарий ежегодно принимает заказ, решает задания и загружает сохранение в действующую кампанию раз в 50 лет. В этом сценарии нет маски соседства из основной серии. Его экономические результаты следует анализировать отдельно.

```bash
python3 tools/check_catalog.py
g++ -std=c++20 -O2 -pthread -Isrc tools/chronicle_soak.cpp build/libsim.a -o build/chronicle_soak
(cd build && ./chronicle_soak 500 847)
g++ -std=c++20 -O2 -DNDEBUG -pthread -Isrc -Ivendor -Ivendor/SDL2 tools/ride_check.cpp build/libsim.a -l:libSDL2-2.0.so.0 -o build/ride_check
(cd build && SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./ride_check)
(cd build && SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./ride_check gl)
```

## Сравнение задержек

`python3 tools/compare_frames.py --read docs/results/2.5/repeats.txt` заново вычислит статистику парной серии. Для собственного сравнения соберите water_check из обеих версий в их каталогах сборки и выполните следующую команду из исходников 2.5. В Linux без графической сессии добавьте `--offscreen`. Для проверки реальной видеокарты оставьте штатную графическую сессию и проверьте драйвер.

```bash
python3 tools/compare_frames.py --before ../AshenCrowns-2.4/build/water_check --after build/water_check --runs 3 --output paired.txt
```

Сценарий меняет порядок версий между парами. Повторный запуск требует нового имени отчёта, чтобы сохранить предыдущий результат. Используйте одинаковые настройки и по возможности остановите фоновые сборки на время проверки.
