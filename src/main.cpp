// Japanese Study App - ImGui + DirectX11 + Edge TTS
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#define NOMINMAX
#include <windows.h>
#include <tchar.h>
#include <string>
#include <vector>
#include <ctime>
#include <algorithm>
#include "edge_tts/edge_tts.h"

// ============================================================
// 1. Data Types
// ============================================================
struct Word {
    std::string kanji;
    std::string kana;
    std::string meaning;
    std::string category;
    int jlptLevel;
    int mastered;
    int timesReviewed;
};

enum class AppMode { MainMenu, Flashcard, WordList, Quiz, Settings };
enum class QuizType { MeaningToJapanese, JapaneseToMeaning, Listening };

// ============================================================
// 2. Vocabulary Database
// ============================================================
static std::vector<Word> BuildVocabulary() {
    return {
        // === Greetings ===
        {"おはよう", "おはよう", "Good morning", "Greetings", 5},
        {"こんにちは", "こんにちは", "Hello", "Greetings", 5},
        {"こんばんは", "こんばんは", "Good evening", "Greetings", 5},
        {"さようなら", "さようなら", "Goodbye", "Greetings", 5},
        {"ありがとう", "ありがとう", "Thank you", "Greetings", 5},
        {"すみません", "すみません", "Excuse me / Sorry", "Greetings", 5},
        {"お願いします", "おねがいします", "Please", "Greetings", 5},
        {"いただきます", "いただきます", "Bon appetit", "Greetings", 5},
        {"ごちそうさまでした", "ごちそうさまでした", "Thanks for the meal", "Greetings", 5},

        // === Numbers ===
        {"一つ", "ひとつ", "One (thing)", "Numbers", 5},
        {"二つ", "ふたつ", "Two (things)", "Numbers", 5},
        {"三つ", "みっつ", "Three (things)", "Numbers", 5},
        {"四つ", "よっつ", "Four (things)", "Numbers", 5},
        {"五つ", "いつつ", "Five (things)", "Numbers", 5},
        {"六つ", "むっつ", "Six (things)", "Numbers", 5},
        {"七つ", "ななつ", "Seven (things)", "Numbers", 5},
        {"八つ", "やっつ", "Eight (things)", "Numbers", 5},
        {"九つ", "ここのつ", "Nine (things)", "Numbers", 5},
        {"十", "じゅう", "Ten", "Numbers", 5},

        // === Date/Time ===
        {"今日", "きょう", "Today", "Date/Time", 5},
        {"明日", "あした", "Tomorrow", "Date/Time", 5},
        {"昨日", "きのう", "Yesterday", "Date/Time", 5},
        {"毎日", "まいにち", "Every day", "Date/Time", 5},
        {"今週", "こんしゅう", "This week", "Date/Time", 4},
        {"来週", "らいしゅう", "Next week", "Date/Time", 4},
        {"先週", "せんしゅう", "Last week", "Date/Time", 4},
        {"朝", "あさ", "Morning", "Date/Time", 5},
        {"昼", "ひる", "Noon", "Date/Time", 5},
        {"夜", "よる", "Night", "Date/Time", 5},

        // === Verbs ===
        {"食べる", "たべる", "To eat", "Verbs", 5},
        {"飲む", "のむ", "To drink", "Verbs", 5},
        {"行く", "いく", "To go", "Verbs", 5},
        {"来る", "くる", "To come", "Verbs", 5},
        {"見る", "みる", "To see / watch", "Verbs", 5},
        {"聞く", "きく", "To hear / ask", "Verbs", 5},
        {"話す", "はなす", "To speak", "Verbs", 5},
        {"読む", "よむ", "To read", "Verbs", 5},
        {"書く", "かく", "To write", "Verbs", 5},
        {"買う", "かう", "To buy", "Verbs", 5},
        {"する", "する", "To do", "Verbs", 5},
        {"勉強する", "べんきょうする", "To study", "Verbs", 5},
        {"仕事する", "しごとする", "To work", "Verbs", 4},
        {"待つ", "まつ", "To wait", "Verbs", 4},
        {"歩く", "あるく", "To walk", "Verbs", 4},

        // === Adjectives ===
        {"大きい", "おおきい", "Big", "Adjectives", 5},
        {"小さい", "ちいさい", "Small", "Adjectives", 5},
        {"新しい", "あたらしい", "New", "Adjectives", 5},
        {"古い", "ふるい", "Old", "Adjectives", 5},
        {"良い", "よい", "Good", "Adjectives", 5},
        {"悪い", "わるい", "Bad", "Adjectives", 5},
        {"高い", "たかい", "Expensive / tall", "Adjectives", 5},
        {"安い", "やすい", "Cheap", "Adjectives", 5},
        {"暑い", "あつい", "Hot (weather)", "Adjectives", 5},
        {"寒い", "さむい", "Cold (weather)", "Adjectives", 5},

        // === Nouns ===
        {"人", "ひと", "Person", "Nouns", 5},
        {"友達", "ともだち", "Friend", "Nouns", 5},
        {"家族", "かぞく", "Family", "Nouns", 5},
        {"先生", "せんせい", "Teacher", "Nouns", 5},
        {"学生", "がくせい", "Student", "Nouns", 5},
        {"会社", "かいしゃ", "Company", "Nouns", 4},
        {"電話", "でんわ", "Telephone", "Nouns", 5},
        {"名前", "なまえ", "Name", "Nouns", 5},
        {"言葉", "ことば", "Word / language", "Nouns", 4},
        {"天気", "てんき", "Weather", "Nouns", 5},

        // === Places ===
        {"学校", "がっこう", "School", "Places", 5},
        {"病院", "びょういん", "Hospital", "Places", 4},
        {"駅", "えき", "Station", "Places", 5},
        {"公園", "こうえん", "Park", "Places", 4},
        {"図書館", "としょかん", "Library", "Places", 4},
        {"喫茶店", "きっさてん", "Coffee shop", "Places", 4},
        {"神社", "じんじゃ", "Shrine", "Places", 4},
        {"店", "みせ", "Shop / store", "Places", 5},

        // === Food ===
        {"ご飯", "ごはん", "Rice / meal", "Food", 5},
        {"パン", "パン", "Bread", "Food", 5},
        {"水", "みず", "Water", "Food", 5},
        {"お茶", "おちゃ", "Tea", "Food", 5},
        {"牛乳", "ぎゅうにゅう", "Milk", "Food", 4},
        {"果物", "くだもの", "Fruit", "Food", 4},
        {"野菜", "やさい", "Vegetable", "Food", 4},
        {"肉", "にく", "Meat", "Food", 5},
        {"魚", "さかな", "Fish", "Food", 5},
        {"寿司", "すし", "Sushi", "Food", 4},

        // === Particles ===
        {"は", "は", "Topic marker", "Particles", 5},
        {"が", "が", "Subject marker", "Particles", 5},
        {"を", "を", "Object marker", "Particles", 5},
        {"に", "に", "Direction / time / purpose", "Particles", 5},
        {"へ", "へ", "Direction marker", "Particles", 5},
        {"で", "で", "Means / location", "Particles", 5},
        {"と", "と", "And / with", "Particles", 5},
        {"から", "から", "From / because", "Particles", 5},
        {"まで", "まで", "Until / as far as", "Particles", 5},
        {"の", "の", "Possession / modification", "Particles", 5},
    };
}

// ============================================================
// 3. Application
// ============================================================
struct StudySession {
    int wordsStudied = 0;
    int correctAnswers = 0;
    int sessionTime = 0;
};

struct App {
    std::vector<Word> vocabulary;
    std::vector<Word*> filteredWords;
    edge_tts::EdgeTTS tts;
    AppMode mode = AppMode::MainMenu;

    int currentCardIndex = 0;
    bool showAnswer = false;

    char searchBuf[128] = "";

    QuizType quizType = QuizType::JapaneseToMeaning;
    std::vector<Word*> quizPool;
    int currentQuestion = 0;
    int correctCount = 0;
    int totalQuestions = 0;
    bool quizFinished = false;
    int selectedAnswer = -1;
    bool answered = false;

    int selectedJlpt = 5;
    int fontSize = 18;
    bool autoSpeak = false;
    char ttsStatus[128] = "";

    StudySession session;

    void Init() {
        vocabulary = BuildVocabulary();
        tts.Init();
        FilterWords();
        ResetQuiz();
    }

    void Shutdown() {
        tts.Shutdown();
    }

    void FilterWords() {
        filteredWords.clear();
        for (auto& w : vocabulary) {
            int levelNum = 6 - w.jlptLevel;
            if (selectedJlpt == 0 || levelNum <= selectedJlpt)
                filteredWords.push_back(&w);
        }
    }

    void SpeakWord(Word* w) {
        if (!w) return;
        tts.Speak(w->kana);
    }

    void ResetQuiz() {
        quizPool.clear();
        for (auto& w : vocabulary) {
            int levelNum = 6 - w.jlptLevel;
            if (selectedJlpt == 0 || levelNum <= selectedJlpt)
                quizPool.push_back(&w);
        }
        currentQuestion = 0;
        correctCount = 0;
        totalQuestions = quizPool.size();
        quizFinished = false;
        selectedAnswer = -1;
        answered = false;
    }
};

static App g_app;

// ============================================================
// 4. Helpers
// ============================================================
static std::string GetExeDir() {
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    std::string exePath(path);
    size_t pos = exePath.find_last_of("\\/");
    return (pos != std::string::npos) ? exePath.substr(0, pos + 1) : "";
}

// ============================================================
// 5. UI Rendering
// ============================================================
static void RenderMainMenu() {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 center = io.DisplaySize;
    center.x *= 0.5f; center.y *= 0.5f;

    ImGui::SetNextWindowPos(ImVec2(center.x - 200, center.y - 250), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(400, 500), ImGuiCond_Always);

    ImGui::Begin("Japanese Study", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);

    ImGui::PushFont(io.Fonts->Fonts[0]);
    ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "  Japanese Study");
    ImGui::PopFont();

    ImGui::Dummy(ImVec2(0, 20));

    struct MenuItem {
        const char* icon;
        const char* label;
        const char* desc;
        AppMode mode;
    };
    MenuItem items[] = {
        {"📖", "Flashcards", "Browse words one by one", AppMode::Flashcard},
        {"📋", "Word List", "View all words and meanings", AppMode::WordList},
        {"🎯", "Quiz", "Test your knowledge", AppMode::Quiz},
        {"⚙", "Settings", "Voice and study options", AppMode::Settings},
    };
    for (auto& item : items) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.15f, 0.25f, 1));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.2f, 0.2f, 0.35f, 1));
        if (ImGui::Button(item.label, ImVec2(360, 60))) {
            g_app.mode = item.mode;
            if (item.mode == AppMode::Quiz) g_app.ResetQuiz();
            if (item.mode == AppMode::Flashcard) g_app.currentCardIndex = 0;
        }
        ImGui::PopStyleColor(2);
        ImGui::SameLine();
        ImGui::Text("%s  %s", item.icon, item.desc);
        ImGui::Dummy(ImVec2(0, 8));
    }

    ImGui::Dummy(ImVec2(0, 20));
    ImGui::Separator();
    int total = (int)g_app.vocabulary.size();
    int mastered = 0;
    for (auto& w : g_app.vocabulary) if (w.mastered >= 3) mastered++;
    ImGui::Text("  Vocabulary: %d words | Mastered: %d/%d", total, mastered, total);
    ImGui::Text("  Voice: %s", g_app.tts.IsAvailable() ? "Edge TTS (online)" : "Not initialized");

    ImGui::End();
}

static void RenderFlashcard() {
    if (g_app.filteredWords.empty()) {
        ImGui::Begin("Flashcards", nullptr, ImGuiWindowFlags_NoCollapse);
        ImGui::Text("No words match the current filter.");
        if (ImGui::Button("Back to Menu")) g_app.mode = AppMode::MainMenu;
        ImGui::End();
        return;
    }

    int total = (int)g_app.filteredWords.size();
    if (g_app.currentCardIndex >= total) g_app.currentCardIndex = 0;
    Word* w = g_app.filteredWords[g_app.currentCardIndex];

    ImGuiIO& io = ImGui::GetIO();
    ImVec2 center = io.DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(center.x * 0.5f - 280, center.y * 0.5f - 220), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(560, 440), ImGuiCond_Always);

    ImGui::Begin("Flashcards", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

    ImGui::ProgressBar((float)(g_app.currentCardIndex + 1) / total, ImVec2(520, 8), "");
    ImGui::Dummy(ImVec2(0, 5));

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.12f, 1));
    ImGui::BeginChild("Card", ImVec2(520, 240), true);
    ImVec2 cardSize = ImGui::GetContentRegionAvail();

    ImGui::Dummy(ImVec2(0, 30));
    float cardCenterX = cardSize.x * 0.5f;
    ImGui::SetCursorPosX(cardCenterX - ImGui::CalcTextSize(w->kanji.c_str()).x * 0.5f);
    ImGui::PushFont(io.Fonts->Fonts[0]);
    ImGui::TextColored(ImVec4(1, 1, 1, 1), "%s", w->kanji.c_str());
    ImGui::PopFont();

    ImGui::Dummy(ImVec2(0, 10));
    if (g_app.showAnswer) {
        ImGui::SetCursorPosX(cardCenterX - ImGui::CalcTextSize(w->kana.c_str()).x * 0.5f);
        ImGui::TextColored(ImVec4(1, 0.7f, 0.1f, 1), "%s", w->kana.c_str());
        ImGui::Dummy(ImVec2(0, 8));
        ImGui::SetCursorPosX(cardCenterX - ImGui::CalcTextSize(w->meaning.c_str()).x * 0.5f);
        ImGui::TextColored(ImVec4(0.5f, 0.8f, 1, 1), "%s", w->meaning.c_str());
        ImGui::Dummy(ImVec2(0, 8));
        ImGui::SetCursorPosX(cardCenterX - 40);
        ImGui::Text("[%s]  JLPT N%d", w->category.c_str(), w->jlptLevel);
    } else {
        ImGui::SetCursorPosX(cardCenterX - 80);
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "Click to reveal answer");
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(0, 10));

    if (ImGui::Button("Speak", ImVec2(120, 36))) {
        g_app.ttsStatus[0] = '\0';
        bool ok = g_app.tts.Speak(w->kana);
        strcpy_s(g_app.ttsStatus, ok ? "Speaking..." : "TTS failed");
    }
    ImGui::SameLine();
    if (ImGui::Button(g_app.showAnswer ? "Hide Answer" : "Show Answer", ImVec2(140, 36)))
        g_app.showAnswer = !g_app.showAnswer;
    ImGui::SameLine();
    if (ImGui::Button("Auto Speak", ImVec2(120, 36))) { g_app.autoSpeak = !g_app.autoSpeak; }
    ImGui::SameLine();
    if (ImGui::Button("Mastery +1", ImVec2(120, 36))) { if (w->mastered < 5) w->mastered++; }

    ImGui::Dummy(ImVec2(0, 10));
    if (ImGui::Button("Previous", ImVec2(170, 40)) && g_app.currentCardIndex > 0) {
        g_app.currentCardIndex--;
        g_app.showAnswer = false;
        g_app.session.wordsStudied++;
    }
    ImGui::SameLine();
    ImGui::SetCursorPosX(cardCenterX - 60);
    ImGui::Text("%d / %d", g_app.currentCardIndex + 1, total);
    ImGui::SameLine();
    ImGui::SetCursorPosX(520 - 170);
    if (ImGui::Button("Next", ImVec2(170, 40)) && g_app.currentCardIndex < total - 1) {
        g_app.currentCardIndex++;
        g_app.showAnswer = false;
        if (g_app.autoSpeak) g_app.SpeakWord(g_app.filteredWords[g_app.currentCardIndex]);
        g_app.session.wordsStudied++;
    }

    ImGui::Dummy(ImVec2(0, 10));
    ImGui::Separator();
    if (ImGui::Button("Back to Menu", ImVec2(520, 30))) {
        g_app.mode = AppMode::MainMenu;
    }

    ImGui::End();
}

static void RenderWordList() {
    ImGui::Begin("Word List", nullptr, ImGuiWindowFlags_NoCollapse);

    ImGui::InputText("Search", g_app.searchBuf, sizeof(g_app.searchBuf));
    ImGui::SameLine();
    if (ImGui::Button("Clear")) { g_app.searchBuf[0] = '\0'; }

    ImGui::Separator();

    ImGui::Columns(5, "WordColumns", false);
    ImGui::Text("Kanji"); ImGui::NextColumn();
    ImGui::Text("Kana"); ImGui::NextColumn();
    ImGui::Text("Meaning"); ImGui::NextColumn();
    ImGui::Text("Category"); ImGui::NextColumn();
    ImGui::Text("Mastery"); ImGui::NextColumn();
    ImGui::Separator();
    ImGui::Columns(1);

    ImGui::BeginChild("WordScroll", ImVec2(0, 0), true);
    ImGui::Columns(5, "WordData", false);

    std::string search = g_app.searchBuf;
    for (auto& w : g_app.vocabulary) {
        if (!search.empty()) {
            bool match = false;
            if (w.kanji.find(search) != std::string::npos) match = true;
            if (w.kana.find(search) != std::string::npos) match = true;
            if (w.meaning.find(search) != std::string::npos) match = true;
            if (!match) continue;
        }

        ImGui::Text("%s", w.kanji.c_str()); ImGui::NextColumn();
        ImGui::Text("%s", w.kana.c_str()); ImGui::NextColumn();
        ImGui::Text("%s", w.meaning.c_str()); ImGui::NextColumn();
        ImGui::Text("%s", w.category.c_str()); ImGui::NextColumn();
        std::string stars;
        for (int i = 0; i < 5; i++) stars += (i < w.mastered) ? "\xe2\x98\x85" : "\xe2\x98\x86";
        ImGui::Text("%s", stars.c_str()); ImGui::NextColumn();
    }
    ImGui::Columns(1);
    ImGui::EndChild();

    ImGui::Separator();
    if (ImGui::Button("Back to Menu")) g_app.mode = AppMode::MainMenu;
    ImGui::End();
}

static void RenderQuiz() {
    if (g_app.quizPool.empty() || g_app.quizFinished) {
        ImGui::Begin("Quiz", nullptr, ImGuiWindowFlags_NoCollapse);
        if (g_app.quizFinished) {
            float rate = (float)g_app.correctCount / g_app.totalQuestions * 100;
            ImGui::Text("Quiz complete!");
            ImGui::Dummy(ImVec2(0, 20));
            char buf[64]; sprintf_s(buf, "Score: %.0f%%", rate);
            ImGui::ProgressBar(rate / 100.0f, ImVec2(400, 40), buf);
            ImGui::Text("Correct: %d / %d", g_app.correctCount, g_app.totalQuestions);
            ImGui::Dummy(ImVec2(0, 10));
            if (ImGui::Button("Retry")) g_app.ResetQuiz();
        } else {
            ImGui::Text("No words available. Adjust your filter or add words.");
        }
        if (ImGui::Button("Back to Menu")) { g_app.mode = AppMode::MainMenu; }
        ImGui::End();
        return;
    }

    Word* current = g_app.quizPool[g_app.currentQuestion];

    ImGuiIO& io = ImGui::GetIO();
    ImVec2 center = io.DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(center.x * 0.5f - 300, center.y * 0.5f - 250), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(600, 500), ImGuiCond_Always);

    ImGui::Begin("Quiz", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

    ImGui::ProgressBar((float)(g_app.currentQuestion) / g_app.totalQuestions, ImVec2(560, 8), "");
    ImGui::Text("Question %d / %d", g_app.currentQuestion + 1, g_app.totalQuestions);
    ImGui::Separator();

    ImGui::Dummy(ImVec2(0, 30));
    ImGui::PushFont(io.Fonts->Fonts[0]);
    float textW = ImGui::CalcTextSize(current->kanji.c_str()).x;
    ImGui::SetCursorPosX(300 - textW * 0.5f);
    ImGui::TextColored(ImVec4(1, 1, 1, 1), "%s", current->kanji.c_str());
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 10));

    ImGui::SetCursorPosX(270);
    if (ImGui::Button("Listen", ImVec2(120, 36))) {
        g_app.SpeakWord(current);
        Beep(440, 100);
    }
    ImGui::Dummy(ImVec2(0, 20));

    if (!g_app.answered) {
        std::vector<Word*> options;
        options.push_back(current);
        srand((unsigned int)time(NULL));
        while ((int)options.size() < 4) {
            int idx = rand() % g_app.quizPool.size();
            Word* opt = g_app.quizPool[idx];
            bool dup = false;
            for (auto* o : options) if (o == opt) { dup = true; break; }
            if (!dup) options.push_back(opt);
        }
        for (int i = (int)options.size() - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            std::swap(options[i], options[j]);
        }

        ImGui::SetCursorPosX(150);
        ImGui::TextColored(ImVec4(0.5f, 0.8f, 1, 1), "Choose the correct reading / meaning:");
        ImGui::Dummy(ImVec2(0, 10));

        for (int i = 0; i < 4; i++) {
            std::string label = options[i]->kana + "  (" + options[i]->meaning + ")";
            if (ImGui::Button(label.c_str(), ImVec2(400, 44))) {
                g_app.answered = true;
                g_app.selectedAnswer = (options[i] == current) ? 1 : 0;
                if (options[i] == current) {
                    g_app.correctCount++;
                    current->mastered = (std::min)(5, current->mastered + 1);
                }
                g_app.session.correctAnswers++;
            }
        }
    } else {
        bool correct = g_app.selectedAnswer == 1;
        if (correct) {
            ImGui::SetCursorPosX(200);
            ImGui::TextColored(ImVec4(0, 1, 0, 1), "Correct!");
        } else {
            ImGui::SetCursorPosX(200);
            ImGui::TextColored(ImVec4(1, 0, 0, 1), "Wrong");
            ImGui::Text("Answer: %s (%s)", current->kana.c_str(), current->meaning.c_str());
        }

        if (ImGui::Button("Next", ImVec2(200, 40))) {
            g_app.currentQuestion++;
            g_app.answered = false;
            g_app.selectedAnswer = -1;
            if (g_app.currentQuestion >= g_app.totalQuestions)
                g_app.quizFinished = true;
        }
    }

    ImGui::Dummy(ImVec2(0, 20));
    ImGui::Separator();
    ImGui::Text("Score: %d / %d", g_app.correctCount, g_app.currentQuestion + (g_app.answered ? 1 : 0));

    if (ImGui::Button("Back to Menu")) {
        g_app.mode = AppMode::MainMenu;
    }
    ImGui::End();
}

static void RenderSettings() {
    ImGui::Begin("Settings", nullptr, ImGuiWindowFlags_NoCollapse);

    ImGui::Text("Voice Settings");
    ImGui::Separator();
    bool edgeOk = g_app.tts.IsAvailable();
    if (edgeOk) {
        ImGui::TextColored(ImVec4(0, 1, 0, 1), "Edge TTS (ja-JP-NanamiNeural)");
    } else {
        ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "Edge TTS not initialized");
    }
    ImGui::TextWrapped("Uses Microsoft online neural TTS. Internet connection required.");
    ImGui::Dummy(ImVec2(0, 10));

    if (ImGui::Button("Test Voice", ImVec2(200, 36))) {
        g_app.ttsStatus[0] = '\0';
        // Test synthesize only - save to temp file
        char tmpPath[MAX_PATH];
        GetTempPathA(MAX_PATH, tmpPath);
        std::string tmpFile = std::string(tmpPath) + "edge_tts_test.mp3";
        bool synched = g_app.tts.SpeakSync("konnichiwa");
        if (synched) {
            strcpy_s(g_app.ttsStatus, "OK - speech played");
        } else {
            strcpy_s(g_app.ttsStatus, "TTS failed (check internet/firewall/proxy)");
        }
    }
    if (g_app.ttsStatus[0]) {
        ImGui::SameLine();
        ImGui::TextColored(
            strstr(g_app.ttsStatus, "OK") ? ImVec4(0,1,0,1) : ImVec4(1,0,0,1),
            "%s", g_app.ttsStatus);
    }

    ImGui::Dummy(ImVec2(0, 20));
    ImGui::Text("Study Settings");
    ImGui::Separator();

    ImGui::Text("Filter by JLPT level:");
    const char* levels[] = { "All", "N5", "N4", "N3", "N2", "N1" };
    ImGui::Combo("##jlpt", &g_app.selectedJlpt, levels, IM_ARRAYSIZE(levels));
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        g_app.FilterWords();
    }

    ImGui::Checkbox("Auto-speak words", &g_app.autoSpeak);
    ImGui::SliderInt("Font size", &g_app.fontSize, 14, 32);

    ImGui::Dummy(ImVec2(0, 10));
    ImGui::Text("Study Statistics");
    ImGui::Separator();
    ImGui::Text("Words studied this session: %d", g_app.session.wordsStudied);
    ImGui::Text("Correct answers: %d", g_app.session.correctAnswers);

    ImGui::Dummy(ImVec2(0, 20));
    if (ImGui::Button("Back to Menu")) g_app.mode = AppMode::MainMenu;

    ImGui::End();
}

// ============================================================
// 6. D3D11 + Win32 Setup
// ============================================================
ID3D11Device*            g_pd3dDevice = NULL;
ID3D11DeviceContext*     g_pd3dDeviceContext = NULL;
IDXGISwapChain*          g_pSwapChain = NULL;
ID3D11RenderTargetView*  g_mainRenderTargetView = NULL;

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEX wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, _T("JapaneseStudy"), NULL };
    ::RegisterClassEx(&wc);
    HWND hwnd = ::CreateWindow(wc.lpszClassName, _T("Japanese Study"), WS_OVERLAPPEDWINDOW, 100, 100, 1280, 800, NULL, NULL, wc.hInstance, NULL);

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        ::UnregisterClass(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ::ShowWindow(hwnd, SW_SHOWDEFAULT);
    ::UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    // Load fonts (Hack Nerd Font + Japanese fallback)
    std::string exeDir = GetExeDir();
    std::string fontPath = exeDir + "fonts/HackNerdFontMono-Regular.ttf";

    ImFontConfig fontConfig;
    fontConfig.OversampleH = 1;
    fontConfig.OversampleV = 1;
    io.Fonts->AddFontFromFileTTF(fontPath.c_str(), (float)g_app.fontSize, &fontConfig);

    fontConfig.MergeMode = true;
    fontConfig.FontNo = 0;
    fontConfig.DstFont = io.Fonts->Fonts[0];

    const char* jpFonts[] = {
        "c:\\Windows\\Fonts\\meiryo.ttc",
        "c:\\Windows\\Fonts\\yugothr.ttc",
        "c:\\Windows\\Fonts\\msgothic.ttc",
    };
    for (auto jpFont : jpFonts) {
        if (io.Fonts->AddFontFromFileTTF(jpFont, (float)g_app.fontSize, &fontConfig,
            io.Fonts->GetGlyphRangesJapanese()))
            break;
    }

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    g_app.Init();

    ImVec4 clear_color = ImVec4(0.1f, 0.1f, 0.15f, 1.00f);
    bool done = false;

    while (!done) {
        MSG msg;
        while (::PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        switch (g_app.mode) {
            case AppMode::MainMenu:  RenderMainMenu(); break;
            case AppMode::Flashcard: RenderFlashcard(); break;
            case AppMode::WordList:  RenderWordList(); break;
            case AppMode::Quiz:      RenderQuiz(); break;
            case AppMode::Settings:  RenderSettings(); break;
        }

        ImGui::Render();
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, (float*)&clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_pSwapChain->Present(1, 0);
    }

    g_app.Shutdown();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    ::DestroyWindow(hwnd);
    ::UnregisterClass(wc.lpszClassName, wc.hInstance);
    return 0;
}

// ============================================================
// 7. D3D11 Implementation
// ============================================================
bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, createDeviceFlags,
            featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain,
            &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext) != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = NULL; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = NULL; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, NULL, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = NULL; }
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;

    switch (msg) {
    case WM_SIZE:
        if (g_pd3dDevice != NULL && wParam != SIZE_MINIMIZED) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_DESTROY:
        ::PostQuitMessage(0);
        return 0;
    }
    return ::DefWindowProc(hWnd, msg, wParam, lParam);
}
