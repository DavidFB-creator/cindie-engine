/**
 * @file own_texts.c
 * @brief What the screens of the engine say.
 */
#include "base/own_texts.h"
#include "base/settings.h"
#include "base/text.h"
#include <SDL3/SDL.h>
#include <string.h>

/** The languages that the engine knows, in the order of each row. */
static const int LANGUAGES[] = {LANG_EN, LANG_ES, LANG_CA, LANG_GL, LANG_FR, LANG_DE, LANG_IT, LANG_PT, LANG_PL,
    LANG_RU, LANG_JA, LANG_ZH, LANG_KO, LANG_AR, LANG_HE, LANG_HI, LANG_TH};

/** @brief A text of the engine. */
typedef struct {
    const char *key; ///< for a game that wants to say it in another way
    const char *says[SDL_arraysize(LANGUAGES)]; ///< in each language
} Said;

/** All of them, in the order of OwnText. */
static const Said TEXTS[OWN_COUNT] = {
    {"own.options", {"Options", "Opciones", "Opcions", "Opcións", "Options", "Optionen", "Opzioni", "Opções", "Opcje",
                        "Настройки", "設定", "选项", "설정", "الخيارات", "אפשרויות", "विकल्प", "ตัวเลือก"}},
    {"own.effects", {"Effects", "Efectos", "Efectes", "Efectos", "Effets", "Effekte", "Effetti", "Efeitos", "Efekty",
                        "Звуки", "効果音", "音效", "효과음", "المؤثرات", "אפקטים", "ध्वनि प्रभाव", "เสียงเอฟเฟกต์"}},
    {"own.music", {"Music", "Música", "Música", "Música", "Musique", "Musik", "Musica", "Música", "Muzyka", "Музыка",
                      "音楽", "音乐", "음악", "الموسيقى", "מוזיקה", "संगीत", "ดนตรี"}},
    {"own.full_screen", {"Full screen", "Pantalla completa", "Pantalla completa", "Pantalla completa", "Plein écran",
                            "Vollbild", "Schermo intero", "Tela cheia", "Pełny ekran", "Полный экран", "全画面", "全屏",
                            "전체 화면", "ملء الشاشة", "מסך מלא", "पूरी स्क्रीन", "เต็มจอ"}},
    {"own.calm",
        {"Less motion", "Menos movimiento", "Menys moviment", "Menos movemento", "Moins de mouvement",
            "Weniger Bewegung", "Meno movimento", "Menos movimento", "Mniej ruchu", "Меньше движения", "動きを減らす",
            "减少动态效果", "움직임 줄이기", "حركة أقل", "פחות תנועה", "कम गति", "ลดการเคลื่อนไหว"}},
    {"own.language", {"Language", "Idioma", "Idioma", "Idioma", "Langue", "Sprache", "Lingua", "Idioma", "Język",
                         "Язык", "言語", "语言", "언어", "اللغة", "שפה", "भाषा", "ภาษา"}},
    {"own.smooth",
        {"Smooth picture", "Imagen sin cortes", "Imatge sense talls", "Imaxe sen cortes", "Image sans coupures",
            "Bild ohne Risse", "Immagine fluida", "Imagem sem cortes", "Płynny obraz", "Плавная картинка", "垂直同期",
            "垂直同步", "수직 동기화", "صورة سلسة", "תמונה חלקה", "स्थिर चित्र", "ภาพไม่ฉีก"}},
    {"own.done", {"Done", "Listo", "Fet", "Listo", "Terminé", "Fertig", "Fatto", "Pronto", "Gotowe", "Готово", "完了",
                     "完成", "완료", "تم", "סיום", "हो गया", "เสร็จ"}},
    {"own.controls", {"Controls", "Controles", "Controls", "Controis", "Commandes", "Steuerung", "Comandi", "Controles",
                         "Sterowanie", "Управление", "操作", "控制", "조작", "التحكم", "פקדים", "नियंत्रण", "การควบคุม"}},
    {"own.mono",
        {"Same in both ears", "Igual en los dos oídos", "Igual a les dues orelles", "Igual nos dous oídos",
            "Pareil dans les deux oreilles", "Auf beiden Ohren gleich", "Uguale in entrambe le orecchie",
            "Igual nos dois ouvidos", "Tak samo w obu uszach", "Одинаково в оба уха", "モノラル音声", "单声道",
            "모노 음향", "الصوت نفسه في الأذنين", "אותו צליל בשתי האוזניים", "दोनों कानों में एक जैसा", "เสียงเท่ากันทั้งสองหู"}},
    {"own.keyboard",
        {"Keyboard", "Teclado", "Teclat", "Teclado", "Clavier", "Tastatur", "Tastiera", "Teclado", "Klawiatura",
            "Клавиатура", "キーボード", "键盘", "키보드", "لوحة المفاتيح", "מקלדת", "कीबोर्ड", "คีย์บอร์ด"}},
    {"own.gamepad", {"Gamepad", "Mando", "Comandament", "Mando", "Manette", "Gamepad", "Gamepad", "Controle", "Pad",
                        "Геймпад", "パッド", "手柄", "게임패드", "يد التحكم", "בקר", "गेमपैड", "จอย"}},
    {"own.press_one", {"Press one…", "Pulsa una…", "Prem-ne una…", "Preme unha…", "Appuyez…", "Drücken…", "Premi…",
                          "Pressione…", "Naciśnij…", "Нажмите…", "押して…", "请按键…", "누르세요…", "اضغط زرًا…",
                          "לחצו על מקש…", "कोई बटन दबाएँ…", "กดปุ่ม…"}},
    {"own.vibration",
        {"Vibration", "Vibración", "Vibració", "Vibración", "Vibration", "Vibration", "Vibrazione", "Vibração",
            "Wibracje", "Вибрация", "振動", "震动", "진동", "الاهتزاز", "רטט", "कंपन", "การสั่น"}},
    {"own.press_once",
        {"Press once, without holding", "Pulsar una vez, sin mantener", "Prémer un cop, sense mantenir",
            "Premer unha vez, sen manter", "Appuyer une fois, sans maintenir", "Einmal drücken statt halten",
            "Premere una volta, senza tenere", "Pressionar uma vez, sem segurar", "Naciśnij raz, bez trzymania",
            "Нажать раз, не удерживая", "長押しなしで切り替え", "按一次代替按住", "길게 누르지 않고 한 번만",
            "ضغطة واحدة بدل الاستمرار", "לחיצה אחת במקום החזקה", "दबाए रखने के बजाय एक बार दबाएँ",
            "กดครั้งเดียวแทนการกดค้าง"}},
    {"own.as_before",
        {"As before", "Como antes", "Com abans", "Como antes", "Par défaut", "Wie vorher", "Come prima", "Como antes",
            "Domyślne", "Как было", "元に戻す", "恢复默认", "기본값", "كما كانت", "כמו קודם", "पहले जैसा", "เหมือนเดิม"}},
    {"own.up", {"Up", "Arriba", "Amunt", "Arriba", "Haut", "Hoch", "Su", "Cima", "Góra", "Вверх", "上", "上", "위",
                   "أعلى", "למעלה", "ऊपर", "ขึ้น"}},
    {"own.down", {"Down", "Abajo", "Avall", "Abaixo", "Bas", "Runter", "Giù", "Baixo", "Dół", "Вниз", "下", "下",
                     "아래", "أسفل", "למטה", "नीचे", "ลง"}},
    {"own.left", {"Left", "Izquierda", "Esquerra", "Esquerda", "Gauche", "Links", "Sinistra", "Esquerda", "Lewo",
                     "Влево", "左", "左", "왼쪽", "يسار", "שמאלה", "बाएँ", "ซ้าย"}},
    {"own.right", {"Right", "Derecha", "Dreta", "Dereita", "Droite", "Rechts", "Destra", "Direita", "Prawo", "Вправо",
                      "右", "右", "오른쪽", "يمين", "ימינה", "दाएँ", "ขวา"}},
    {"own.saves", {"Saved games", "Partidas guardadas", "Partides desades", "Partidas gardadas", "Parties sauvegardées",
                      "Spielstände", "Partite salvate", "Jogos salvos", "Zapisane gry", "Сохранения", "セーブデータ",
                      "存档", "저장된 게임", "الألعاب المحفوظة", "משחקים שמורים", "सहेजे गए खेल", "เกมที่บันทึกไว้"}},
    {"own.empty", {"Empty", "Vacía", "Buida", "Baleira", "Vide", "Leer", "Vuota", "Vazio", "Puste", "Пусто", "空き",
                      "空", "비어 있음", "فارغ", "ריק", "खाली", "ว่าง"}},
    {"own.broken",
        {"It cannot be read", "No se puede leer", "No es pot llegir", "Non se pode ler", "Illisible", "Nicht lesbar",
            "Non si può leggere", "Não pode ser lido", "Nie można odczytać", "Не читается", "読み込めません",
            "无法读取", "읽을 수 없음", "لا يمكن قراءته", "לא ניתן לקריאה", "पढ़ा नहीं जा सका", "อ่านไม่ได้"}},
    {"own.erase", {"Erase", "Borrar", "Esborrar", "Borrar", "Effacer", "Löschen", "Elimina", "Apagar", "Usuń",
                      "Удалить", "削除", "删除", "삭제", "حذف", "מחיקה", "मिटाएँ", "ลบ"}},
    {"own.sure", {"Sure?", "¿Seguro?", "Segur?", "Seguro?", "Sûr ?", "Sicher?", "Sicuro?", "Certeza?", "Na pewno?",
                     "Точно?", "本当に？", "确定？", "정말요?", "متأكد؟", "בטוח?", "पक्का?", "แน่ใจไหม"}},
    {"own.back", {"Back", "Volver", "Tornar", "Volver", "Retour", "Zurück", "Indietro", "Voltar", "Wróć", "Назад",
                     "戻る", "返回", "뒤로", "رجوع", "חזרה", "वापस", "กลับ"}},
    {"own.card_gone",
        {"The graphics card has stopped answering. Open the game again.",
            "La tarjeta gráfica ha dejado de responder. Vuelve a abrir el juego.",
            "La targeta gràfica ha deixat de respondre. Torna a obrir el joc.",
            "A tarxeta gráfica deixou de responder. Volve abrir o xogo.",
            "La carte graphique ne répond plus. Rouvrez le jeu.",
            "Die Grafikkarte antwortet nicht mehr. Bitte das Spiel neu starten.",
            "La scheda grafica non risponde più. Riapri il gioco.",
            "A placa de vídeo parou de responder. Abra o jogo de novo.",
            "Karta graficzna przestała odpowiadać. Uruchom grę ponownie.",
            "Видеокарта перестала отвечать. Откройте игру снова.",
            "グラフィックカードが応答していません。ゲームを再起動してください。", "显卡停止响应。请重新打开游戏。",
            "그래픽 카드가 응답하지 않습니다. 게임을 다시 실행하세요.",
            "توقفت بطاقة الرسوميات عن الاستجابة. افتح اللعبة من جديد.", "כרטיס המסך הפסיק להגיב. פתחו את המשחק מחדש.",
            "ग्राफ़िक्स कार्ड ने जवाब देना बंद कर दिया है। खेल को फिर से खोलें।", "การ์ดจอหยุดตอบสนอง กรุณาเปิดเกมใหม่"}},
    {"own.files_missing",
        {"Some files of the game are missing, or somebody has changed them. Install it again.",
            "Faltan archivos del juego, o alguien los ha cambiado. Vuelve a instalarlo.",
            "Falten fitxers del joc, o algú els ha canviat. Torna’l a instal·lar.",
            "Faltan ficheiros do xogo, ou alguén os cambiou. Volve instalalo.",
            "Il manque des fichiers du jeu, ou quelqu’un les a modifiés. Réinstallez-le.",
            "Dateien des Spiels fehlen oder wurden verändert. Bitte neu installieren.",
            "Mancano dei file del gioco, o qualcuno li ha modificati. Reinstallalo.",
            "Faltam arquivos do jogo, ou alguém os alterou. Instale-o de novo.",
            "Brakuje plików gry albo ktoś je zmienił. Zainstaluj ją ponownie.",
            "Не хватает файлов игры, или кто-то их изменил. Установите её заново.",
            "ゲームのファイルが足りないか、変更されています。再インストールしてください。",
            "游戏文件缺失或已被更改。请重新安装。", "게임 파일이 없거나 변경되었습니다. 다시 설치하세요.",
            "بعض ملفات اللعبة مفقودة أو تم تغييرها. ثبّت اللعبة من جديد.",
            "חסרים קבצים של המשחק, או שמישהו שינה אותם. התקינו אותו מחדש.",
            "खेल की कुछ फ़ाइलें नहीं हैं या बदल दी गई हैं। इसे फिर से इंस्टॉल करें।", "ไฟล์ของเกมบางไฟล์หายไปหรือถูกแก้ไข กรุณาติดตั้งใหม่"}}};

/** @brief What one of them says. */
const char *text_own(OwnText which) {
    const char *of_game = text_get(TEXTS[which].key);
    if (strcmp(of_game, TEXTS[which].key) != 0) {
        return of_game;
    }
    for (size_t i = 0; i < SDL_arraysize(LANGUAGES); i++) {
        if (LANGUAGES[i] == settings.language) {
            return TEXTS[which].says[i];
        }
    }
    return TEXTS[which].says[0];
}
