# Japanese Study

A Japanese vocabulary learning desktop app built with ImGui, DirectX11, and Edge TTS.

## Features

- **Flashcards** — browse words, reveal readings/meanings
- **Word List** — search and filter all vocabulary
- **Quiz** — multiple-choice tests (Japanese→English / English→Japanese)
- **Voice** — Edge online TTS (ja-JP-NanamiNeural) for pronunciation
- **JLPT filter** — study by level (N5–N1)

## Build

Requires vcpkg with `imgui`, `Boost`, `OpenSSL`, `nlohmann-json`.

```bash
cmake -B build
cmake --build build --config Release
```

## Run

```bash
build/Release/japanese-study.exe
```

## Vocabulary

80+ words across categories: Greetings, Numbers, Dates, Verbs, Adjectives, Nouns, Places, Food, Particles.

## License

MIT
