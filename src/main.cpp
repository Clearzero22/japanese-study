// Japanese Study App - ImGui + DirectX11 + SAPI TTS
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
#include <sapi.h>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

// ============================================================
// 1. Data Types
// ============================================================
struct Word {
    std::string kanji;      // 漢字
    std::string kana;       // かな (reading)
    std::string meaning;    // 中文释义
    std::string category;   // 分类
    int jlptLevel;          // JLPT 等级 (5 = N5, 4 = N4, ...)
    int mastered;           // 掌握程度 0-5
    int timesReviewed;      // 复习次数
};

enum class AppMode { MainMenu, Flashcard, WordList, Quiz, Settings };
enum class QuizType { MeaningToJapanese, JapaneseToMeaning, Listening };

// ============================================================
// 2. Vocabulary Database
// ============================================================
static std::vector<Word> BuildVocabulary() {
    return {
        // === 挨拶 (Greetings) ===
        {"おはよう", "おはよう", "早上好", "挨拶", 5},
        {"こんにちは", "こんにちは", "你好", "挨拶", 5},
        {"こんばんは", "こんばんは", "晚上好", "挨拶", 5},
        {"さようなら", "さようなら", "再见", "挨拶", 5},
        {"ありがとう", "ありがとう", "谢谢", "挨拶", 5},
        {"すみません", "すみません", "对不起/打扰了", "挨拶", 5},
        {"お願いします", "おねがいします", "拜托了/请", "挨拶", 5},
        {"いただきます", "いただきます", "我开动了", "挨拶", 5},
        {"ごちそうさまでした", "ごちそうさまでした", "多谢款待", "挨拶", 5},

        // === 数字 (Numbers) ===
        {"一つ", "ひとつ", "一个", "数字", 5},
        {"二つ", "ふたつ", "两个", "数字", 5},
        {"三つ", "みっつ", "三个", "数字", 5},
        {"四つ", "よっつ", "四个", "数字", 5},
        {"五つ", "いつつ", "五个", "数字", 5},
        {"六つ", "むっつ", "六个", "数字", 5},
        {"七つ", "ななつ", "七个", "数字", 5},
        {"八つ", "やっつ", "八个", "数字", 5},
        {"九つ", "ここのつ", "九个", "数字", 5},
        {"十", "じゅう", "十", "数字", 5},

        // === 日時 (Date/Time) ===
        {"今日", "きょう", "今天", "日時", 5},
        {"明日", "あした", "明天", "日時", 5},
        {"昨日", "きのう", "昨天", "日時", 5},
        {"毎日", "まいにち", "每天", "日時", 5},
        {"今週", "こんしゅう", "这周", "日時", 4},
        {"来週", "らいしゅう", "下周", "日時", 4},
        {"先週", "せんしゅう", "上周", "日時", 4},
        {"朝", "あさ", "早上", "日時", 5},
        {"昼", "ひる", "中午", "日時", 5},
        {"夜", "よる", "晚上", "日時", 5},

        // === 動詞 (Verbs) ===
        {"食べる", "たべる", "吃", "動詞", 5},
        {"飲む", "のむ", "喝", "動詞", 5},
        {"行く", "いく", "去", "動詞", 5},
        {"来る", "くる", "来", "動詞", 5},
        {"見る", "みる", "看", "動詞", 5},
        {"聞く", "きく", "听/问", "動詞", 5},
        {"話す", "はなす", "说/谈", "動詞", 5},
        {"読む", "よむ", "读", "動詞", 5},
        {"書く", "かく", "写", "動詞", 5},
        {"買う", "かう", "买", "動詞", 5},
        {"する", "する", "做", "動詞", 5},
        {"勉強する", "べんきょうする", "学习", "動詞", 5},
        {"仕事する", "しごとする", "工作", "動詞", 4},
        {"待つ", "まつ", "等待", "動詞", 4},
        {"歩く", "あるく", "走路", "動詞", 4},

        // === 形容詞 (Adjectives) ===
        {"大きい", "おおきい", "大的", "形容詞", 5},
        {"小さい", "ちいさい", "小的", "形容詞", 5},
        {"新しい", "あたらしい", "新的", "形容詞", 5},
        {"古い", "ふるい", "旧的", "形容詞", 5},
        {"良い", "よい", "好的", "形容詞", 5},
        {"悪い", "わるい", "坏的", "形容詞", 5},
        {"高い", "たかい", "高的/贵的", "形容詞", 5},
        {"安い", "やすい", "便宜的", "形容詞", 5},
        {"暑い", "あつい", "热的", "形容詞", 5},
        {"寒い", "さむい", "冷的", "形容詞", 5},

        // === 名詞 (Nouns) ===
        {"人", "ひと", "人", "名詞", 5},
        {"友達", "ともだち", "朋友", "名詞", 5},
        {"家族", "かぞく", "家人", "名詞", 5},
        {"先生", "せんせい", "老师", "名詞", 5},
        {"学生", "がくせい", "学生", "名詞", 5},
        {"会社", "かいしゃ", "公司", "名詞", 4},
        {"電話", "でんわ", "电话", "名詞", 5},
        {"名前", "なまえ", "名字", "名詞", 5},
        {"言葉", "ことば", "语言/单词", "名詞", 4},
        {"天気", "てんき", "天气", "名詞", 5},

        // === 場所 (Places) ===
        {"学校", "がっこう", "学校", "場所", 5},
        {"病院", "びょういん", "医院", "場所", 4},
        {"駅", "えき", "车站", "場所", 5},
        {"公園", "こうえん", "公园", "場所", 4},
        {"図書館", "としょかん", "图书馆", "場所", 4},
        {"喫茶店", "きっさてん", "咖啡店", "場所", 4},
        {"神社", "じんじゃ", "神社", "場所", 4},
        {"店", "みせ", "店铺", "場所", 5},

        // === 食べ物 (Food) ===
        {"ご飯", "ごはん", "米饭/餐", "食べ物", 5},
        {"パン", "パン", "面包", "食べ物", 5},
        {"水", "みず", "水", "食べ物", 5},
        {"お茶", "おちゃ", "茶", "食べ物", 5},
        {"牛乳", "ぎゅうにゅう", "牛奶", "食べ物", 4},
        {"果物", "くだもの", "水果", "食べ物", 4},
        {"野菜", "やさい", "蔬菜", "食べ物", 4},
        {"肉", "にく", "肉", "食べ物", 5},
        {"魚", "さかな", "鱼", "食べ物", 5},
        {"寿司", "すし", "寿司", "食べ物", 4},

        // === 助詞 (Particles) ===
        {"は", "は", "主题标记", "助詞", 5},
        {"が", "が", "主格标记", "助詞", 5},
        {"を", "を", "宾格标记", "助詞", 5},
        {"に", "に", "方向/时间/目的", "助詞", 5},
        {"へ", "へ", "方向标记", "助詞", 5},
        {"で", "で", "手段/场所", "助詞", 5},
        {"と", "と", "和/共同", "助詞", 5},
        {"から", "から", "从/因为", "助詞", 5},
        {"まで", "まで", "到/为止", "助詞", 5},
        {"の", "の", "所属/修饰", "助詞", 5},
    };
}

// ============================================================
// 3. TTS Engine (SAPI)
// ============================================================
class TTSEngine {
    ISpVoice* pVoice = nullptr;
    bool japaneseAvailable = false;
    std::string currentVoiceName;
    bool isSpeaking = false;

public:
    bool Init() {
        if (FAILED(::CoInitializeEx(NULL, COINIT_APARTMENTTHREADED)))
            return false;
        if (FAILED(CoCreateInstance(CLSID_SpVoice, NULL, CLSCTX_ALL, IID_ISpVoice, (void**)&pVoice)))
            return false;

        // 扫描可用日语语音
        ISpObjectTokenCategory* pCategory = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_SpObjectTokenCategory, NULL, CLSCTX_ALL, IID_ISpObjectTokenCategory, (void**)&pCategory))) {
            pCategory->SetId(L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech_OneCore\\Voices", FALSE);
            IEnumSpObjectTokens* pEnum = nullptr;
            if (SUCCEEDED(pCategory->EnumTokens(NULL, NULL, &pEnum))) {
                ULONG count = 0;
                pEnum->GetCount(&count);
                for (ULONG i = 0; i < count; i++) {
                    ISpObjectToken* pToken = nullptr;
                    if (SUCCEEDED(pEnum->Next(1, &pToken, NULL))) {
                        WCHAR* pszDesc = nullptr;
                        if (SUCCEEDED(pToken->GetStringValue(L"", &pszDesc))) {
                            std::wstring desc(pszDesc);
                            if (desc.find(L"Japanese") != std::wstring::npos || desc.find(L"ja-") != std::wstring::npos) {
                                japaneseAvailable = true;
                                char buf[256];
                                WideCharToMultiByte(CP_UTF8, 0, pszDesc, -1, buf, 256, NULL, NULL);
                                currentVoiceName = buf;
                            }
                            ::CoTaskMemFree(pszDesc);
                        }
                        pToken->Release();
                    }
                }
                pEnum->Release();
            }
            pCategory->Release();
        }
        return true;
    }

    void Shutdown() {
        if (pVoice) { pVoice->Release(); pVoice = nullptr; }
        ::CoUninitialize();
    }

    bool JapaneseAvailable() { return japaneseAvailable; }

    void Speak(const std::string& text) {
        if (!pVoice) return;
        isSpeaking = true;
        int len = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, NULL, 0);
        std::wstring wtext(len, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &wtext[0], len);
        pVoice->Speak(wtext.c_str(), SPF_ASYNC | SPF_IS_NOT_XML, NULL);
        // 等待播放直到 "stop" 或播完
    }

    void SpeakSync(const std::string& text) {
        if (!pVoice) return;
        isSpeaking = true;
        int len = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, NULL, 0);
        std::wstring wtext(len, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &wtext[0], len);
        pVoice->Speak(wtext.c_str(), SPF_DEFAULT, NULL);
        isSpeaking = false;
    }

    void Stop() {
        if (pVoice) pVoice->Speak(NULL, SPF_PURGEBEFORESPEAK, NULL);
        isSpeaking = false;
    }

    bool IsSpeaking() { return isSpeaking; }
};

// ============================================================
// 4. Application
// ============================================================
struct StudySession {
    int wordsStudied = 0;
    int correctAnswers = 0;
    int sessionTime = 0; // seconds
};

struct App {
    // Core
    std::vector<Word> vocabulary;
    std::vector<Word*> filteredWords;
    TTSEngine tts;
    AppMode mode = AppMode::MainMenu;

    // Flashcard
    int currentCardIndex = 0;
    bool showAnswer = false;

    // Word List
    char searchBuf[128] = "";

    // Quiz
    QuizType quizType = QuizType::JapaneseToMeaning;
    std::vector<Word*> quizPool;
    int currentQuestion = 0;
    int correctCount = 0;
    int totalQuestions = 0;
    bool quizFinished = false;
    int selectedAnswer = -1;
    bool answered = false;

    // Settings
    int selectedJlpt = 5; // 0 = all
    int fontSize = 18;
    bool autoSpeak = false;

    // Study tracking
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
// 5. Helpers
// ============================================================
static std::string GetExeDir() {
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    std::string exePath(path);
    size_t pos = exePath.find_last_of("\\/");
    return (pos != std::string::npos) ? exePath.substr(0, pos + 1) : "";
}

// ============================================================
// 6. UI Rendering
// ============================================================
static void RenderMainMenu() {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 center = io.DisplaySize;
    center.x *= 0.5f; center.y *= 0.5f;

    ImGui::SetNextWindowPos(ImVec2(center.x - 200, center.y - 250), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(400, 500), ImGuiCond_Always);

    ImGui::Begin("日本語学習", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);

    ImGui::PushFont(io.Fonts->Fonts[0]);
    ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "  日本語学習アプリ");
    ImGui::PopFont();

    ImGui::Dummy(ImVec2(0, 20));

    struct MenuItem {
        const char* icon;
        const char* label;
        const char* desc;
        AppMode mode;
    };
    MenuItem items[] = {
        {"📖", "单词卡片", "浏览单词，逐词学习", AppMode::Flashcard},
        {"📋", "单词列表", "查看所有单词和释义", AppMode::WordList},
        {"🎯", "学习测验", "选择题模式测试掌握度", AppMode::Quiz},
        {"⚙", "设置", "调整语音和学习选项", AppMode::Settings},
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
    ImGui::Text("  词库: %d 词 | 已掌握: %d/%d", total, mastered, total);
    ImGui::Text("  日语语音: %s", g_app.tts.JapaneseAvailable() ? "✅ 可用" : "❌ 未安装");

    ImGui::End();
}

static void RenderFlashcard() {
    if (g_app.filteredWords.empty()) {
        ImGui::Begin("单词卡片", nullptr, ImGuiWindowFlags_NoCollapse);
        ImGui::Text("没有符合条件的单词");
        if (ImGui::Button("返回主菜单")) g_app.mode = AppMode::MainMenu;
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

    ImGui::Begin("单词卡片", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

    // 顶部进度
    ImGui::ProgressBar((float)(g_app.currentCardIndex + 1) / total, ImVec2(520, 8), "");
    ImGui::Dummy(ImVec2(0, 5));

    // 单词卡片区域
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.08f, 0.12f, 1));
    ImGui::BeginChild("Card", ImVec2(520, 240), true);
    ImVec2 cardSize = ImGui::GetContentRegionAvail();

    // 日语文本 - 居中
    ImGui::Dummy(ImVec2(0, 30));
    float cardCenterX = cardSize.x * 0.5f;
    ImGui::SetCursorPosX(cardCenterX - ImGui::CalcTextSize(w->kanji.c_str()).x * 0.5f);
    ImGui::PushFont(io.Fonts->Fonts[0]);
    ImGui::TextColored(ImVec4(1, 1, 1, 1), "%s", w->kanji.c_str());
    ImGui::PopFont();

    // 假名读法 / 答案区域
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
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "点击显示答案");
    }
    ImGui::EndChild();
    ImGui::PopStyleColor();

    // 按钮区域
    ImGui::Dummy(ImVec2(0, 10));

    // 第一行: 音频 + 显示答案
    if (ImGui::Button("🔊 朗读", ImVec2(120, 36))) { g_app.SpeakWord(w); }
    ImGui::SameLine();
    if (ImGui::Button(g_app.showAnswer ? "🔍 隐藏答案" : "🔍 显示答案", ImVec2(140, 36)))
        g_app.showAnswer = !g_app.showAnswer;
    ImGui::SameLine();
    if (ImGui::Button("🔁 自动朗读", ImVec2(120, 36))) { g_app.autoSpeak = !g_app.autoSpeak; }
    ImGui::SameLine();
    if (ImGui::Button("✅ 已掌握 +1", ImVec2(120, 36))) { if (w->mastered < 5) w->mastered++; }

    // 第二行: 导航
    ImGui::Dummy(ImVec2(0, 10));
    if (ImGui::Button("◀ 上一个", ImVec2(170, 40)) && g_app.currentCardIndex > 0) {
        g_app.currentCardIndex--;
        g_app.showAnswer = false;
        g_app.session.wordsStudied++;
    }
    ImGui::SameLine();
    ImGui::SetCursorPosX(cardCenterX - 60);
    ImGui::Text("%d / %d", g_app.currentCardIndex + 1, total);
    ImGui::SameLine();
    ImGui::SetCursorPosX(520 - 170);
    if (ImGui::Button("下一个 ▶", ImVec2(170, 40)) && g_app.currentCardIndex < total - 1) {
        g_app.currentCardIndex++;
        g_app.showAnswer = false;
        if (g_app.autoSpeak) g_app.SpeakWord(g_app.filteredWords[g_app.currentCardIndex]);
        g_app.session.wordsStudied++;
    }

    // 底部
    ImGui::Dummy(ImVec2(0, 10));
    ImGui::Separator();
    if (ImGui::Button("← 返回主菜单", ImVec2(520, 30))) {
        g_app.mode = AppMode::MainMenu;
    }

    ImGui::End();
}

static void RenderWordList() {
    ImGui::Begin("单词列表", nullptr, ImGuiWindowFlags_NoCollapse);

    // 搜索栏
    ImGui::InputText("搜索", g_app.searchBuf, sizeof(g_app.searchBuf));
    ImGui::SameLine();
    if (ImGui::Button("清空")) { g_app.searchBuf[0] = '\0'; }

    ImGui::Separator();

    // 表头
    ImGui::Columns(5, "WordColumns", false);
    ImGui::Text("日本語"); ImGui::NextColumn();
    ImGui::Text("読み"); ImGui::NextColumn();
    ImGui::Text("中文"); ImGui::NextColumn();
    ImGui::Text("分类"); ImGui::NextColumn();
    ImGui::Text("掌握"); ImGui::NextColumn();
    ImGui::Separator();
    ImGui::Columns(1);

    // 列表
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
        // 掌握程度星星
        std::string stars;
        for (int i = 0; i < 5; i++) stars += (i < w.mastered) ? "★" : "☆";
        ImGui::Text("%s", stars.c_str()); ImGui::NextColumn();
    }
    ImGui::Columns(1);
    ImGui::EndChild();

    ImGui::Separator();
    if (ImGui::Button("← 返回主菜单")) g_app.mode = AppMode::MainMenu;
    ImGui::End();
}

static void RenderQuiz() {
    if (g_app.quizPool.empty() || g_app.quizFinished) {
        ImGui::Begin("学习测验", nullptr, ImGuiWindowFlags_NoCollapse);
        if (g_app.quizFinished) {
            float rate = (float)g_app.correctCount / g_app.totalQuestions * 100;
            ImGui::Text("测验完成！");
            ImGui::Dummy(ImVec2(0, 20));
            char buf[64]; sprintf_s(buf, "正确率: %.0f%%", rate);
            ImGui::ProgressBar(rate / 100.0f, ImVec2(400, 40), buf);
            ImGui::Text("正确: %d / %d", g_app.correctCount, g_app.totalQuestions);
            ImGui::Dummy(ImVec2(0, 10));
            if (ImGui::Button("重新测验")) g_app.ResetQuiz();
        } else {
            ImGui::Text("没有可用的单词。请先添加单词或调整筛选条件。");
        }
        if (ImGui::Button("← 返回主菜单")) { g_app.mode = AppMode::MainMenu; }
        ImGui::End();
        return;
    }

    Word* current = g_app.quizPool[g_app.currentQuestion];

    ImGuiIO& io = ImGui::GetIO();
    ImVec2 center = io.DisplaySize;
    ImGui::SetNextWindowPos(ImVec2(center.x * 0.5f - 300, center.y * 0.5f - 250), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(600, 500), ImGuiCond_Always);

    ImGui::Begin("学习测验", nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

    // 进度
    ImGui::ProgressBar((float)(g_app.currentQuestion) / g_app.totalQuestions, ImVec2(560, 8), "");
    ImGui::Text("问题 %d / %d", g_app.currentQuestion + 1, g_app.totalQuestions);
    ImGui::Separator();

    // 题目区域
    ImGui::Dummy(ImVec2(0, 30));
    ImGui::PushFont(io.Fonts->Fonts[0]);
    float textW = ImGui::CalcTextSize(current->kanji.c_str()).x;
    ImGui::SetCursorPosX(300 - textW * 0.5f);
    ImGui::TextColored(ImVec4(1, 1, 1, 1), "%s", current->kanji.c_str());
    ImGui::PopFont();
    ImGui::Dummy(ImVec2(0, 10));

    // 音频按钮
    ImGui::SetCursorPosX(270);
    if (ImGui::Button("🔊 听读音", ImVec2(120, 36))) {
        g_app.SpeakWord(current);
        Beep(440, 100);
    }
    ImGui::Dummy(ImVec2(0, 20));

    // 答案选项
    if (!g_app.answered) {
        // 生成选项：1个正确答案 + 3个干扰项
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
        // 打乱
        for (int i = (int)options.size() - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            std::swap(options[i], options[j]);
        }

        ImGui::SetCursorPosX(150);
        ImGui::TextColored(ImVec4(0.5f, 0.8f, 1, 1), "选择正确的发音/意思：");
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
        // 显示结果
        bool correct = g_app.selectedAnswer == 1;
        if (correct) {
            ImGui::SetCursorPosX(200);
            ImGui::TextColored(ImVec4(0, 1, 0, 1), "✅ 正确！");
        } else {
            ImGui::SetCursorPosX(200);
            ImGui::TextColored(ImVec4(1, 0, 0, 1), "❌ 错误");
            ImGui::Text("正确答案: %s (%s)", current->kana.c_str(), current->meaning.c_str());
        }

        if (ImGui::Button("下一题 →", ImVec2(200, 40))) {
            g_app.currentQuestion++;
            g_app.answered = false;
            g_app.selectedAnswer = -1;
            if (g_app.currentQuestion >= g_app.totalQuestions)
                g_app.quizFinished = true;
        }
    }

    ImGui::Dummy(ImVec2(0, 20));
    ImGui::Separator();
    ImGui::Text("正确率: %d / %d", g_app.correctCount, g_app.currentQuestion + (g_app.answered ? 1 : 0));

    if (ImGui::Button("← 返回主菜单")) {
        g_app.mode = AppMode::MainMenu;
    }
    ImGui::End();
}

static void RenderSettings() {
    ImGui::Begin("设置", nullptr, ImGuiWindowFlags_NoCollapse);

    ImGui::Text("语音设置");
    ImGui::Separator();
    if (g_app.tts.JapaneseAvailable()) {
        ImGui::TextColored(ImVec4(0, 1, 0, 1), "✅ 日语语音已安装");
    } else {
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "❌ 未检测到日语语音");
        ImGui::TextWrapped("请安装日语语音包：");
        ImGui::TextWrapped("设置 → 时间和语言 → 语言 → 添加日语语言包");
        ImGui::TextWrapped("或使用 Windows Update 下载日语 TTS 语音。");
    }
    ImGui::Dummy(ImVec2(0, 10));

    if (ImGui::Button("测试语音", ImVec2(200, 36))) {
        g_app.tts.SpeakSync("こんにちは");
    }

    ImGui::Dummy(ImVec2(0, 20));
    ImGui::Text("学习设置");
    ImGui::Separator();

    ImGui::Text("筛选 JLPT 等级：");
    const char* levels[] = { "全部", "N5", "N4", "N3", "N2", "N1" };
    ImGui::Combo("##jlpt", &g_app.selectedJlpt, levels, IM_ARRAYSIZE(levels));
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        g_app.FilterWords();
    }

    ImGui::Checkbox("自动朗读单词", &g_app.autoSpeak);
    ImGui::SliderInt("字体大小", &g_app.fontSize, 14, 32);

    ImGui::Dummy(ImVec2(0, 10));
    ImGui::Text("学习统计");
    ImGui::Separator();
    ImGui::Text("本次学习: %d 词", g_app.session.wordsStudied);
    ImGui::Text("测验正确: %d 次", g_app.session.correctAnswers);

    ImGui::Dummy(ImVec2(0, 20));
    if (ImGui::Button("← 返回主菜单")) g_app.mode = AppMode::MainMenu;

    ImGui::End();
}

// ============================================================
// 7. D3D11 + Win32 Setup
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
    WNDCLASSEX wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0, GetModuleHandle(NULL), NULL, NULL, NULL, NULL, _T("日本語学習"), NULL };
    ::RegisterClassEx(&wc);
    HWND hwnd = ::CreateWindow(wc.lpszClassName, _T("日本語学習アプリ - Japanese Study"), WS_OVERLAPPEDWINDOW, 100, 100, 1280, 800, NULL, NULL, wc.hInstance, NULL);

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

    // 加载字体 (Hack Nerd Font + 中/日文字体)
    std::string exeDir = GetExeDir();
    std::string fontPath = exeDir + "fonts/HackNerdFontMono-Regular.ttf";
    ImFontConfig fontConfig;
    fontConfig.PixelSnapH = true;
    ImFont* mainFont = io.Fonts->AddFontFromFileTTF(fontPath.c_str(), (float)g_app.fontSize, &fontConfig);

    // 合并日语字体 (Yu Gothic / Meiryo)
    fontConfig.MergeMode = true;
    fontConfig.FontNo = 0;
    io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\msgothic.ttc", (float)g_app.fontSize, &fontConfig,
        io.Fonts->GetGlyphRangesJapanese());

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

        // Render current mode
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
// 8. D3D11 Implementation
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
