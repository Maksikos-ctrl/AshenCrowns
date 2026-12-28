# Rise of Nations · контроль перед выпуском

Статус — предварительная сборка для локального тестирования. Номер схемы сохранений 22. Авторизация на публикацию отсутствует.

## Быстрый маршрут

1. Распакуйте пакет Windows в чистую папку. Включите звук и пройдите первую главу. Проверьте запуск без аудиоустройства. Сверьте русскую, английскую и словацкую версии журнала.
2. Соберите исходники на ARM64 Mac и на Linux. Пройдите путь строительства и прибытия. Повторите с параметром `--opengl`, сравните кадры и версию контекста. По умолчанию выбран SDL2.
3. Проверьте на копии слота из 2.2, что сохранились казна, здания, люди и размещение войск. Перезапишите слот дважды и проверьте резервные копии. При откате на 2.2 понадобится файл прежнего формата.
4. Из каталога сборки запустите `./AshenCrowns --benchmark` и `./AshenCrowns --benchmark --opengl`. Запишите разрешение, драйвер, модель процессора и видеокарты. На реальном устройстве проверьте также сворачивание окна, смену монитора и отключение звука.
5. Перед выпуском завершите локализацию событий и прежних панелей, проверьте права на распространение всех ресурсов и музыки, выберите лицензию проекта, подпишите и проверьте пакеты на целевых системах. Получите отдельное разрешение владельца на публикацию.

## Воспроизведение дополнительных проверок в Linux

Выполняйте из корня проекта после сборки в каталоге build. В командах указан системный файл SDL2 из Linux-стенда. Для других систем замените флаг линковщика.

```bash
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

Драйвер трейлера воспроизводит заранее заданные действия через игровой интерфейс. Для проверки боёв вызывает отдельные учения. Монтаж включает переходы между советом, аудиенциями, путешествием и двумя сражениями. Управление и камера задаются программно. Запускайте в отдельном каталоге сборки с данными, поскольку создаются файлы кадров и тестовые слоты.

```bash
g++ -std=c++20 -O1 -pthread -DNDEBUG -Isrc -Ivendor -Ivendor/SDL2 tools/trailer.cpp build/libsim.a -l:libSDL2-2.0.so.0 -o build/trailer
cd build
set -o pipefail
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy ./trailer | ffmpeg -y -f rawvideo -pix_fmt bgra -r 21 -s 1440x930 -i - -c:v libx264 -preset veryfast -crf 18 -pix_fmt yuv420p film.mp4
ffmpeg -y -i film.mp4 -f s16le -ar 22050 -ac 2 -i movie23.raw -c:v copy -c:a aac -b:a 128k -movflags +faststart preview.mp4
```
