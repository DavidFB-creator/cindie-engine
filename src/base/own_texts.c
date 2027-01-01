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
    LANG_RU, LANG_JA, LANG_ZH, LANG_KO};

/** @brief A text of the engine. */
typedef struct {
    const char *key; ///< for a game that wants to say it in another way
    const char *says[SDL_arraysize(LANGUAGES)]; ///< in each language
} Said;

/** All of them, in the order of OwnText. */
static const Said TEXTS[OWN_COUNT] = {
    {"own.options", {"Options", "Opciones", "Opcions", "Opcións", "Options", "Optionen", "Opzioni", "Opções", "Opcje",
                        "Настройки", "設定", "选项", "설정"}},
    {"own.effects", {"Effects", "Efectos", "Efectes", "Efectos", "Effets", "Effekte", "Effetti", "Efeitos", "Efekty",
                        "Звуки", "効果音", "音效", "효과음"}},
    {"own.music", {"Music", "Música", "Música", "Música", "Musique", "Musik", "Musica", "Música", "Muzyka", "Музыка",
                      "音楽", "音乐", "음악"}},
    {"own.full_screen",
        {"Full screen", "Pantalla completa", "Pantalla completa", "Pantalla completa", "Plein écran", "Vollbild",
            "Schermo intero", "Tela cheia", "Pełny ekran", "Полный экран", "全画面", "全屏", "전체 화면"}},
    {"own.calm", {"Less motion", "Menos movimiento", "Menys moviment", "Menos movemento", "Moins de mouvement",
                     "Weniger Bewegung", "Meno movimento", "Menos movimento", "Mniej ruchu", "Меньше движения",
                     "動きを減らす", "减少动态效果", "움직임 줄이기"}},
    {"own.language", {"Language", "Idioma", "Idioma", "Idioma", "Langue", "Sprache", "Lingua", "Idioma", "Język",
                         "Язык", "言語", "语言", "언어"}},
    {"own.smooth", {"Smooth picture", "Imagen sin cortes", "Imatge sense talls", "Imaxe sen cortes",
                       "Image sans coupures", "Bild ohne Risse", "Immagine fluida", "Imagem sem cortes", "Płynny obraz",
                       "Плавная картинка", "垂直同期", "垂直同步", "수직 동기화"}},
    {"own.done", {"Done", "Listo", "Fet", "Listo", "Terminé", "Fertig", "Fatto", "Pronto", "Gotowe", "Готово", "完了",
                     "完成", "완료"}},
    {"own.controls", {"Controls", "Controles", "Controls", "Controis", "Commandes", "Steuerung", "Comandi", "Controles",
                         "Sterowanie", "Управление", "操作", "控制", "조작"}},
    {"own.mono", {"Same in both ears", "Igual en los dos oídos", "Igual a les dues orelles", "Igual nos dous oídos",
                     "Pareil dans les deux oreilles", "Auf beiden Ohren gleich", "Uguale in entrambe le orecchie",
                     "Igual nos dois ouvidos", "Tak samo w obu uszach", "Одинаково в оба уха", "モノラル音声", "单声道",
                     "모노 음향"}},
    {"own.keyboard", {"Keyboard", "Teclado", "Teclat", "Teclado", "Clavier", "Tastatur", "Tastiera", "Teclado",
                         "Klawiatura", "Клавиатура", "キーボード", "键盘", "키보드"}},
    {"own.gamepad", {"Gamepad", "Mando", "Comandament", "Mando", "Manette", "Gamepad", "Gamepad", "Controle", "Pad",
                        "Геймпад", "パッド", "手柄", "게임패드"}},
    {"own.press_one", {"Press one…", "Pulsa una…", "Prem-ne una…", "Preme unha…", "Appuyez…", "Drücken…", "Premi…",
                          "Pressione…", "Naciśnij…", "Нажмите…", "押して…", "请按键…", "누르세요…"}},
    {"own.vibration", {"Vibration", "Vibración", "Vibració", "Vibración", "Vibration", "Vibration", "Vibrazione",
                          "Vibração", "Wibracje", "Вибрация", "振動", "震动", "진동"}},
    {"own.press_once",
        {"Press once, without holding", "Pulsar una vez, sin mantener", "Prémer un cop, sense mantenir",
            "Premer unha vez, sen manter", "Appuyer une fois, sans maintenir", "Einmal drücken statt halten",
            "Premere una volta, senza tenere", "Pressionar uma vez, sem segurar", "Naciśnij raz, bez trzymania",
            "Нажать раз, не удерживая", "長押しなしで切り替え", "按一次代替按住", "길게 누르지 않고 한 번만"}},
    {"own.as_before", {"As before", "Como antes", "Com abans", "Como antes", "Par défaut", "Wie vorher", "Come prima",
                          "Como antes", "Domyślne", "Как было", "元に戻す", "恢复默认", "기본값"}},
    {"own.up", {"Up", "Arriba", "Amunt", "Arriba", "Haut", "Hoch", "Su", "Cima", "Góra", "Вверх", "上", "上", "위"}},
    {"own.down",
        {"Down", "Abajo", "Avall", "Abaixo", "Bas", "Runter", "Giù", "Baixo", "Dół", "Вниз", "下", "下", "아래"}},
    {"own.left", {"Left", "Izquierda", "Esquerra", "Esquerda", "Gauche", "Links", "Sinistra", "Esquerda", "Lewo",
                     "Влево", "左", "左", "왼쪽"}},
    {"own.right", {"Right", "Derecha", "Dreta", "Dereita", "Droite", "Rechts", "Destra", "Direita", "Prawo", "Вправо",
                      "右", "右", "오른쪽"}},
    {"own.saves", {"Saved games", "Partidas guardadas", "Partides desades", "Partidas gardadas", "Parties sauvegardées",
                      "Spielstände", "Partite salvate", "Jogos salvos", "Zapisane gry", "Сохранения", "セーブデータ",
                      "存档", "저장된 게임"}},
    {"own.empty", {"Empty", "Vacía", "Buida", "Baleira", "Vide", "Leer", "Vuota", "Vazio", "Puste", "Пусто", "空き",
                      "空", "비어 있음"}},
    {"own.broken", {"It cannot be read", "No se puede leer", "No es pot llegir", "Non se pode ler", "Illisible",
                       "Nicht lesbar", "Non si può leggere", "Não pode ser lido", "Nie można odczytać", "Не читается",
                       "読み込めません", "无法读取", "읽을 수 없음"}},
    {"own.erase", {"Erase", "Borrar", "Esborrar", "Borrar", "Effacer", "Löschen", "Elimina", "Apagar", "Usuń",
                      "Удалить", "削除", "删除", "삭제"}},
    {"own.sure", {"Sure?", "¿Seguro?", "Segur?", "Seguro?", "Sûr ?", "Sicher?", "Sicuro?", "Certeza?", "Na pewno?",
                     "Точно?", "本当に？", "确定？", "정말요?"}},
    {"own.back", {"Back", "Volver", "Tornar", "Volver", "Retour", "Zurück", "Indietro", "Voltar", "Wróć", "Назад",
                     "戻る", "返回", "뒤로"}},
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
            "그래픽 카드가 응답하지 않습니다. 게임을 다시 실행하세요."}},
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
            "游戏文件缺失或已被更改。请重新安装。", "게임 파일이 없거나 변경되었습니다. 다시 설치하세요."}}};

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
