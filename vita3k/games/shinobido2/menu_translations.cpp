// Vita3K emulator project
// Copyright (C) 2026 Vita3K team
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

#include "menu_translations.h"

namespace shinobido2 {

namespace {

game_frontend::MenuTranslations build_translations() {
    game_frontend::MenuTranslations t;

    // -------------------------------------------------------------------------
    // French (Français)
    // -------------------------------------------------------------------------
    t["french"] = {
        { "setting.display.frame_rate.title", "Fréquence d'images" },
        { "setting.display.frame_rate.help", "Fréquence d'images des missions. Les menus, le hub et les scènes après un chargement restent à 30 ips. Le HUD et le menu pause des missions s'animent plus vite aux fréquences supérieures. Redémarrage requis." },
        { "setting.audio.effects.title", "Effets sonores (réverbe, fondus)" },
        { "setting.audio.effects.help", "Réverbe et fondus tels que le jeu les demande (Désactivé : le son sec des versions précédentes, pour comparaison). Lu au démarrage." },
        { "setting.game.language.title", "Langue" },
        { "setting.game.language.help", "Langue du texte du jeu et des dialogues Vita. Les langues disponibles dépendent de votre édition. Redémarrage requis." },
        { "setting.game.skip_intro.title", "Passer les logos d'intro" },
        { "setting.game.skip_intro.help", "Ignore les logos des studios au démarrage : le film d'ouverture suit aussitôt l'écran de chargement (Start le passe, comme sur Vita)." },
        { "setting.game.left_stick_sensitivity.title", "Sensibilité du stick gauche" },
        { "setting.game.left_stick_sensitivity.help", "Ajuste la réponse du stick gauche de la manette (déplacement). Effet immédiat." },
        { "setting.game.right_stick_sensitivity.title", "Sensibilité du stick droit" },
        { "setting.game.right_stick_sensitivity.help", "Ajuste la réponse du stick droit de la manette (caméra). Effet immédiat." },
        { "setting.cheats.infinite_health.title", "Santé infinie" },
        { "setting.cheats.infinite_health.help", "En mission, votre santé revient au maximum dès qu’elle baisse. Un coup qui vous fait perdre toute votre santé peut encore vous mettre à terre." },
        { "setting.cheats.infinite_tools.title", "Outils de ninja illimités" },
        { "setting.cheats.infinite_tools.help", "En mission, les outils de ninja et les objets se reconstituent après usage. S’il ne reste qu’un exemplaire, un doublon est ajouté. Le doublon est retiré à la désactivation ou à la fin de la mission." },
        { "setting.cheats.one_hit_kills.title", "Élimination en un coup" },
        { "setting.cheats.one_hit_kills.help", "En mission, tous les autres personnages tombent en un coup : leur santé reste à 1. Les alliés aussi, dans les missions qui en comptent." },
        { "setting.cheats.max_money.title", "Argent au maximum" },
        { "setting.cheats.max_money.help", "Maintient votre argent à 9 999 999." },
        { "setting.cheats.max_stats.title", "Statistiques au maximum" },
        { "setting.cheats.max_stats.help", "Monte le niveau des deux personnages à 99, l'endurance à 200, l'attaque, la défense et la zankoku à 100 et SP à 255 (les valeurs des patchs de sauvegarde d'Apollo). La santé suit l'endurance dès la mission suivante." },
        { "touch.caution", "Attention (tactile)" },
    };

    // -------------------------------------------------------------------------
    // Spanish (Español)
    // -------------------------------------------------------------------------
    t["spanish"] = {
        { "setting.display.frame_rate.title", "Tasa de fotogramas" },
        { "setting.display.frame_rate.help", "Tasa de fotogramas de las misiones. Los menús, el hub y las escenas tras una carga se mantienen a 30 fps. El HUD y el menú de pausa de las misiones se animan más rápido con tasas más altas. Reinicia para aplicar." },
        { "setting.audio.effects.title", "Efectos de sonido (reverb, desvanecidos)" },
        { "setting.audio.effects.help", "Reverb y desvanecidos tal como los pide el juego (Desactivado: el sonido seco de las versiones anteriores, para comparar). Se lee al iniciar." },
        { "setting.game.language.title", "Idioma" },
        { "setting.game.language.help", "Idioma del texto del juego y de los diálogos de Vita. Los idiomas disponibles dependen de tu edición. Reinicia para aplicar." },
        { "setting.game.skip_intro.title", "Omitir logos iniciales" },
        { "setting.game.skip_intro.help", "Omite los logotipos de las compañías al iniciar: la película de apertura sigue al instante a la pantalla de carga (Start la salta, como en Vita)." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. stick izquierdo" },
        { "setting.game.left_stick_sensitivity.help", "Ajusta la respuesta del stick izquierdo del mando (movimiento). Se aplica al instante." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. stick derecho" },
        { "setting.game.right_stick_sensitivity.help", "Ajusta la respuesta del stick derecho del mando (cámara). Se aplica al instante." },
        { "setting.cheats.infinite_health.title", "Salud infinita" },
        { "setting.cheats.infinite_health.help", "En misiones, tu salud se rellena al máximo en cuanto baja. Un golpe que la agote de una vez aún puede derribarte." },
        { "setting.cheats.infinite_tools.title", "Herramientas ninja ilimitadas" },
        { "setting.cheats.infinite_tools.help", "En misiones, las herramientas ninja y los objetos se reponen tras el uso. Si solo queda una unidad, se añade una copia. La copia se retira al desactivar el truco o al terminar la misión." },
        { "setting.cheats.one_hit_kills.title", "Derrotar de un golpe" },
        { "setting.cheats.one_hit_kills.help", "En misiones, todos los demás personajes caen de un golpe: su salud se mantiene en 1. Los aliados también, en las misiones que los tengan." },
        { "setting.cheats.max_money.title", "Dinero al máximo" },
        { "setting.cheats.max_money.help", "Mantiene tu dinero en 9.999.999." },
        { "setting.cheats.max_stats.title", "Estadísticas al máximo" },
        { "setting.cheats.max_stats.help", "Sube el nivel de los dos personajes a 99, la resistencia a 200, el ataque, la defensa y la zankoku a 100 y SP a 255 (los valores de los parches de guardado de Apollo). La salud sigue a la resistencia desde la siguiente misión." },
        { "touch.caution", "Precaución (táctil)" },
    };

    // -------------------------------------------------------------------------
    // German (Deutsch)
    // -------------------------------------------------------------------------
    t["german"] = {
        { "setting.display.frame_rate.title", "Bildrate" },
        { "setting.display.frame_rate.help", "Bildrate der Missionen. Menüs, Hub und Szenen nach dem Laden bleiben bei 30 fps. Mission-HUD und Pause-Menü animieren bei höheren Raten schneller. Neustart zum Anwenden." },
        { "setting.audio.effects.title", "Soundeffekte (Reverb, Ausblends)" },
        { "setting.audio.effects.help", "Reverb und Ausblends, wie das Spiel sie verlangt (Aus: der trockene Klang früherer Builds, zum Vergleich). Wird beim Spielstart gelesen." },
        { "setting.game.language.title", "Sprache" },
        { "setting.game.language.help", "Sprache für Spieltexte und Vita-Dialoge. Welche Sprachen verfügbar sind, hängt von deiner Edition ab. Neustart zum Anwenden." },
        { "setting.game.skip_intro.title", "Intro-Logos überspringen" },
        { "setting.game.skip_intro.help", "Überspringt die Firmenlogos beim Start: Der Eröffnungsfilm folgt direkt auf den Ladebildschirm (Start überspringt ihn, wie auf der Vita)." },
        { "setting.game.left_stick_sensitivity.title", "Empfindlichkeit linker Stick" },
        { "setting.game.left_stick_sensitivity.help", "Passt die Reaktion des linken Gamepad-Sticks an (Bewegung). Gilt sofort." },
        { "setting.game.right_stick_sensitivity.title", "Empfindlichkeit rechter Stick" },
        { "setting.game.right_stick_sensitivity.help", "Passt die Reaktion des rechten Gamepad-Sticks an (Kamera). Gilt sofort." },
        { "setting.cheats.infinite_health.title", "Unendliche Gesundheit" },
        { "setting.cheats.infinite_health.help", "In Missionen wird deine Gesundheit sofort wieder voll aufgefüllt. Ein Treffer, der sie komplett auf einmal abzieht, kann dich noch besiegen." },
        { "setting.cheats.infinite_tools.title", "Unbegrenzte Ninja-Werkzeuge" },
        { "setting.cheats.infinite_tools.help", "In Missionen werden Ninja-Werkzeuge und Items nach Gebrauch aufgefüllt. Bleibt nur ein Exemplar, kommt ein zweites hinzu. Das Ersatzexemplar entfällt beim Ausschalten oder beim Missionsende." },
        { "setting.cheats.one_hit_kills.title", "Besiegen mit einem Treffer" },
        { "setting.cheats.one_hit_kills.help", "In Missionen fallen alle anderen Figuren mit einem Treffer: Ihre Gesundheit bleibt bei 1. Verbündete ebenfalls, in Missionen, die solche haben." },
        { "setting.cheats.max_money.title", "Maximales Geld" },
        { "setting.cheats.max_money.help", "Hält dein Geld dauerhaft auf 9.999.999." },
        { "setting.cheats.max_stats.title", "Maximale Werte" },
        { "setting.cheats.max_stats.help", "Setzt das Level beider Figuren auf 99, Ausdauer auf 200, Angriff, Verteidigung und Zankoku auf 100 sowie SP auf 255 (die Werte der Speicherpatches von Apollo). Gesundheit folgt ab der nächsten Mission der Ausdauer." },
        { "touch.caution", "Vorsicht (Touch)" },
    };

    // -------------------------------------------------------------------------
    // Italian (Italiano)
    // -------------------------------------------------------------------------
    t["italian"] = {
        { "setting.display.frame_rate.title", "Frame rate" },
        { "setting.display.frame_rate.help", "Frame rate delle missioni. Menu, hub e scene dopo un caricamento restano a 30 fps. HUD e menu di pausa delle missioni si animano più velocemente a frame rate più alti. Riavvia per applicare." },
        { "setting.audio.effects.title", "Effetti sonori (riverbero, dissolvenze)" },
        { "setting.audio.effects.help", "Riverbero e dissolvenze come li richiede il gioco (Disattivo: il suono asciutto delle build precedenti, per confronto). Letto all'avvio." },
        { "setting.game.language.title", "Lingua" },
        { "setting.game.language.help", "Lingua del testo di gioco e dei dialoghi Vita. Le lingue disponibili dipendono dalla tua edizione. Riavvia per applicare." },
        { "setting.game.skip_intro.title", "Salta loghi iniziali" },
        { "setting.game.skip_intro.help", "Salta i loghi delle case al via: il filmato di apertura segue subito la schermata di caricamento (Start lo salta, come su Vita)." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. stick sinistro" },
        { "setting.game.left_stick_sensitivity.help", "Regola la risposta dello stick sinistro del controller (movimento). Ha effetto immediato." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. stick destro" },
        { "setting.game.right_stick_sensitivity.help", "Regola la risposta dello stick destro del controller (telecamera). Ha effetto immediato." },
        { "setting.cheats.infinite_health.title", "Salute infinita" },
        { "setting.cheats.infinite_health.help", "Nelle missioni la salute si ricarica al massimo appena scende. Un colpo che la azzera in una volta può ancora abbatterti." },
        { "setting.cheats.infinite_tools.title", "Attrezzi ninja illimitati" },
        { "setting.cheats.infinite_tools.help", "Nelle missioni, attrezzi ninja e oggetti si ricaricano dopo l'uso. Se resta un solo esemplare, ne viene aggiunto uno di scorta. La scorta extra viene rimossa alla disattivazione o alla fine della missione." },
        { "setting.cheats.one_hit_kills.title", "Uccisione in un colpo" },
        { "setting.cheats.one_hit_kills.help", "Nelle missioni, tutti gli altri personaggi cadono con un colpo: la loro salute resta a 1. Anche gli alleati, nelle missioni che li hanno." },
        { "setting.cheats.max_money.title", "Soldi al massimo" },
        { "setting.cheats.max_money.help", "Mantiene i tuoi soldi a 9.999.999." },
        { "setting.cheats.max_stats.title", "Caratteristiche al massimo" },
        { "setting.cheats.max_stats.help", "Porta il livello di entrambi i personaggi a 99, la resistenza a 200, attacco, difesa e zankoku a 100 e SP a 255 (i valori delle save patch di Apollo). La salute segue la resistenza dalla missione successiva." },
        { "touch.caution", "Attenzione (touch)" },
    };

    // -------------------------------------------------------------------------
    // Portuguese (Português)
    // -------------------------------------------------------------------------
    t["portuguese"] = {
        { "setting.display.frame_rate.title", "Taxa de quadros" },
        { "setting.display.frame_rate.help", "Taxa de quadros das missões. Menús, o hub e as cenas após um carregamento ficam em 30 fps. O HUD e o menu de pausa das missões animam mais rápido em taxas mais altas. Reinicie para aplicar." },
        { "setting.audio.effects.title", "Efeitos sonoros (reverb, fades)" },
        { "setting.audio.effects.help", "Reverb e fade-outs como o jogo pede (Desligado: o som seco das builds anteriores, para comparação). Lido quando o jogo inicia." },
        { "setting.game.language.title", "Idioma" },
        { "setting.game.language.help", "Idioma do texto do jogo e dos diálogos do Vita. Os idiomas disponíveis dependem da sua edição. Reinicie para aplicar." },
        { "setting.game.skip_intro.title", "Pular logos de abertura" },
        { "setting.game.skip_intro.help", "Pula os logotipos das empresas ao iniciar: o filme de abertura segue a tela de carregamento imediatamente (Start o pula, como no Vita)." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. analógico esq." },
        { "setting.game.left_stick_sensitivity.help", "Ajusta a resposta do analógico esquerdo do controle (movimento). Tem efeito imediato." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. analógico dir." },
        { "setting.game.right_stick_sensitivity.help", "Ajusta a resposta do analógico direito do controle (câmera). Tem efeito imediato." },
        { "setting.cheats.infinite_health.title", "Vida infinita" },
        { "setting.cheats.infinite_health.help", "Em missões, sua vida volta ao máximo assim que cai. Um golpe que zere toda a vida de uma vez ainda pode derrubá-lo." },
        { "setting.cheats.infinite_tools.title", "Ferramentas ninja ilimitadas" },
        { "setting.cheats.infinite_tools.help", "Nas missões, ferramentas ninja e itens são repostos após o uso. Se restar só uma unidade, outra será adicionada como reserva. A reserva é removida ao desligar o truque ou ao fim da missão." },
        { "setting.cheats.one_hit_kills.title", "Abate em um golpe" },
        { "setting.cheats.one_hit_kills.help", "Nas missões, todos os outros personagens caem com um golpe: a vida deles fica em 1. Os aliados também, nas missões que os têm." },
        { "setting.cheats.max_money.title", "Dinheiro no máximo" },
        { "setting.cheats.max_money.help", "Mantém seu dinheiro em 9.999.999." },
        { "setting.cheats.max_stats.title", "Atributos no máximo" },
        { "setting.cheats.max_stats.help", "Eleva o nível dos dois personagens para 99, a resistência para 200, ataque, defesa e zankoku para 100 e SP para 255 (os valores dos save patches do Apollo). A vida segue a resistência a partir da próxima missão." },
        { "touch.caution", "Cuidado (toque)" },
    };

    // -------------------------------------------------------------------------
    // Chinese Traditional (繁體中文)
    // -------------------------------------------------------------------------
    t["chinese_t"] = {
        { "setting.display.frame_rate.title", "影格率" },
        { "setting.display.frame_rate.help", "任務的影格率。選單、據點與載入後的場景維持 30 fps。任務的 HUD 與暫停選單在較高影格率下動畫更快。重新啟動後生效。" },
        { "setting.audio.effects.title", "音效（殘響、淡出）" },
        { "setting.audio.effects.help", "依遊戲所需套用殘響與淡出（關閉：舊版本的乾澀音效，供比較）。遊戲啟動時讀取。" },
        { "setting.game.language.title", "語言" },
        { "setting.game.language.help", "遊戲文字與 Vita 對話框的語言。可用的語言依您的版本而定。重新啟動後生效。" },
        { "setting.game.skip_intro.title", "略過片頭標誌" },
        { "setting.game.skip_intro.help", "啟動時略過公司標誌：載入畫面後隨即播放開場影片（可如 Vita 一樣按 Start 跳過）。" },
        { "setting.game.left_stick_sensitivity.title", "左搖桿靈敏度" },
        { "setting.game.left_stick_sensitivity.help", "調整手把左搖桿（移動）的反應強度。立即生效。" },
        { "setting.game.right_stick_sensitivity.title", "右搖桿靈敏度" },
        { "setting.game.right_stick_sensitivity.help", "調整手把右搖桿（視角）的反應強度。立即生效。" },
        { "setting.cheats.infinite_health.title", "無限體力" },
        { "setting.cheats.infinite_health.help", "任務中體力一減少就會立即補滿，但單次攻擊若耗盡體力，仍可能倒下。" },
        { "setting.cheats.infinite_tools.title", "忍具無限" },
        { "setting.cheats.infinite_tools.help", "任務中，忍具與道具使用後會補充。只剩一個時會額外增加一個備用品。關閉或任務結束時，備用品會移除。" },
        { "setting.cheats.one_hit_kills.title", "一擊必殺" },
        { "setting.cheats.one_hit_kills.help", "任務中，所有其他角色皆一擊倒下：他們的生命值保持為 1。有盟友的任務中，盟友亦然。" },
        { "setting.cheats.max_money.title", "金錢最大" },
        { "setting.cheats.max_money.help", "將金錢維持在 9,999,999。" },
        { "setting.cheats.max_stats.title", "能力值最大" },
        { "setting.cheats.max_stats.help", "將兩名角色的等級提升至 99、耐力提升至 200、攻擊、防禦與 zankoku 提升至 100、SP 提升至 255（Apollo 存檔修補程式的數值）。生命值從下一項任務起跟隨耐力變化。" },
        { "touch.caution", "警戒（觸控）" },
    };

    // -------------------------------------------------------------------------
    // Chinese Simplified (简体中文)
    // -------------------------------------------------------------------------
    t["chinese_s"] = {
        { "setting.display.frame_rate.title", "帧率" },
        { "setting.display.frame_rate.help", "任务的帧率。菜单、据点与载入后的场景保持 30 fps。任务 HUD 与暂停菜单在较高帧率下动画更快。重新启动后生效。" },
        { "setting.audio.effects.title", "音效（混响、淡出）" },
        { "setting.audio.effects.help", "按游戏所需应用混响与淡出（关闭：旧版本的干涩音效，供比较）。游戏启动时读取。" },
        { "setting.game.language.title", "语言" },
        { "setting.game.language.help", "游戏文字与 Vita 对话框的语言。可用语言依您的版本而定。重新启动后生效。" },
        { "setting.game.skip_intro.title", "跳过片头标志" },
        { "setting.game.skip_intro.help", "启动时跳过公司标志：载入画面后随即播放开场影片（可像 Vita 一样按 Start 跳过）。" },
        { "setting.game.left_stick_sensitivity.title", "左摇杆灵敏度" },
        { "setting.game.left_stick_sensitivity.help", "调整手柄左摇杆（移动）的响应强度。立即生效。" },
        { "setting.game.right_stick_sensitivity.title", "右摇杆灵敏度" },
        { "setting.game.right_stick_sensitivity.help", "调整手柄右摇杆（视角）的响应强度。立即生效。" },
        { "setting.cheats.infinite_health.title", "无限体力" },
        { "setting.cheats.infinite_health.help", "任务中体力一减少就会立即回满，但单次攻击若耗尽体力，仍可能倒下。" },
        { "setting.cheats.infinite_tools.title", "忍具无限" },
        { "setting.cheats.infinite_tools.help", "任务中，忍具与道具使用后会自动补充。只剩一个时会额外添加一个备用品。关闭或任务结束时，备用品会移除。" },
        { "setting.cheats.one_hit_kills.title", "一击必杀" },
        { "setting.cheats.one_hit_kills.help", "任务中，所有其他角色都会一击倒下：他们的生命值保持为 1。有盟友的任务中，盟友亦然。" },
        { "setting.cheats.max_money.title", "金钱最大" },
        { "setting.cheats.max_money.help", "将金钱保持在 9,999,999。" },
        { "setting.cheats.max_stats.title", "能力值最大" },
        { "setting.cheats.max_stats.help", "将两名角色的等级提升至 99、耐力提升至 200、攻击、防御与 zankoku 提升至 100、SP 提升至 255（Apollo 存档补丁的数值）。生命值从下一任务起跟随耐力变化。" },
        { "touch.caution", "警戒（触控）" },
    };

    // -------------------------------------------------------------------------
    // Korean (한국어)
    // -------------------------------------------------------------------------
    t["korean"] = {
        { "setting.display.frame_rate.title", "프레임률" },
        { "setting.display.frame_rate.help", "미션 프레임률입니다. 메뉴, 허브, 로드 후 장면은 30fps로 유지됩니다. 미션 HUD와 일시정지 메뉴는 높은 프레임률에서 더 빠르게 움직입니다. 재시작 후 적용됩니다." },
        { "setting.audio.effects.title", "음향 효과(리버브, 페이드)" },
        { "setting.audio.effects.help", "게임이 요구하는 대로 리버브와 페이드아웃을 적용합니다(끄면 이전 빌드의 메마른 소리, 비교용). 게임 시작 시 읽습니다." },
        { "setting.game.language.title", "언어" },
        { "setting.game.language.help", "게임 텍스트와 Vita 대화 상자의 언어입니다. 사용 가능한 언어는 에디션에 따라 다릅니다. 재시작 후 적용됩니다." },
        { "setting.game.skip_intro.title", "인트로 로고 건너뛰기" },
        { "setting.game.skip_intro.help", "시작할 때 회사 로고를 건너뛰어 로딩 화면 직후 오프닝 영상이 재생됩니다(Vita와 마찬가지로 Start로 건너뛸 수 있습니다)." },
        { "setting.game.left_stick_sensitivity.title", "왼쪽 스틱 감도" },
        { "setting.game.left_stick_sensitivity.help", "게임패드 왼쪽 스틱(이동)의 반응 강도를 조절합니다. 즉시 적용됩니다." },
        { "setting.game.right_stick_sensitivity.title", "오른쪽 스틱 감도" },
        { "setting.game.right_stick_sensitivity.help", "게임패드 오른쪽 스틱(카메라)의 반응 강도를 조절합니다. 즉시 적용됩니다." },
        { "setting.cheats.infinite_health.title", "무한 체력" },
        { "setting.cheats.infinite_health.help", "미션 중 체력이 줄어들면 즉시 최대치로 회복됩니다. 한 번에 체력을 모두 잃으면 쓰러질 수 있습니다." },
        { "setting.cheats.infinite_tools.title", "닌자 도구 무제한" },
        { "setting.cheats.infinite_tools.help", "미션에서 닌자 도구와 아이템은 사용한 뒤 보충됩니다. 하나만 남으면 여분이 하나 추가됩니다. 기능을 끄거나 미션이 끝나면 여분은 사라집니다." },
        { "setting.cheats.one_hit_kills.title", "일격 처치" },
        { "setting.cheats.one_hit_kills.help", "미션에서 다른 모든 캐릭터가 한 번에 쓰러집니다: 체력이 1로 유지됩니다. 아군이 있는 미션에서는 아군도 마찬가지입니다." },
        { "setting.cheats.max_money.title", "돈 최대치" },
        { "setting.cheats.max_money.help", "돈을 9,999,999로 유지합니다." },
        { "setting.cheats.max_stats.title", "스탯 최대치" },
        { "setting.cheats.max_stats.help", "두 캐릭터의 레벨을 99, 스태미나를 200, 공격·방어·zankoku를 100, SP를 255로 올립니다(Apollo의 세이브 패치 값). 체력은 다음 미션부터 스태미나를 따라갑니다." },
        { "touch.caution", "경계(터치)" },
    };

    // -------------------------------------------------------------------------
    // Russian (Русский)
    // -------------------------------------------------------------------------
    t["russian"] = {
        { "setting.display.frame_rate.title", "Частота кадров" },
        { "setting.display.frame_rate.help", "Частота кадров в миссиях. Меню, хаб и сцены после загрузки остаются на 30 кадрах/с. HUD и меню паузы миссии анимируются быстрее на высокой частоте. Перезапустите, чтобы применить." },
        { "setting.audio.effects.title", "Звуковые эффекты (реверберация, затухание)" },
        { "setting.audio.effects.help", "Реверберация и затухания так, как просит игра (Выкл: сухой звук прежних сборок — для сравнения). Считывается при запуске игры." },
        { "setting.game.language.title", "Язык" },
        { "setting.game.language.help", "Язык игрового текста и диалогов Vita. Доступные языки зависят от издания. Перезапустите, чтобы применить." },
        { "setting.game.skip_intro.title", "Пропустить заставки" },
        { "setting.game.skip_intro.help", "Пропускает логотипы компаний при запуске: вступительный ролик сразу следует за загрузочным экраном (кнопка Start пропускает его, как на Vita)." },
        { "setting.game.left_stick_sensitivity.title", "Чувствительность левого стика" },
        { "setting.game.left_stick_sensitivity.help", "Настраивает реакцию левого стика геймпада (перемещение). Действует сразу." },
        { "setting.game.right_stick_sensitivity.title", "Чувствительность правого стика" },
        { "setting.game.right_stick_sensitivity.help", "Настраивает реакцию правого стика геймпада (камера). Действует сразу." },
        { "setting.cheats.infinite_health.title", "Бесконечное здоровье" },
        { "setting.cheats.infinite_health.help", "Во время миссии здоровье восстанавливается сразу после получения урона. Удар, снимающий всё здоровье сразу, всё ещё может сбить с ног." },
        { "setting.cheats.infinite_tools.title", "Бесконечные ниндзя-инструменты" },
        { "setting.cheats.infinite_tools.help", "В миссиях ниндзя-инструменты и предметы пополняются после использования. Если остался один предмет, добавляется запасной. Запасной исчезает при отключении или по окончании миссии." },
        { "setting.cheats.one_hit_kills.title", "Убийство с одного удара" },
        { "setting.cheats.one_hit_kills.help", "В миссиях все остальные персонажи падают с одного удара: их здоровье остаётся на единице. Союзники тоже — в миссиях, где они есть." },
        { "setting.cheats.max_money.title", "Максимум денег" },
        { "setting.cheats.max_money.help", "Поддерживает ваши деньги на уровне 9 999 999." },
        { "setting.cheats.max_stats.title", "Максимальные характеристики" },
        { "setting.cheats.max_stats.help", "Поднимает уровень обоих персонажей до 99, выносливость до 200, атаку, защиту и zankoku до 100, а SP до 255 (значения из save-патчей Apollo). Здоровье следует за выносливостью начиная со следующей миссии." },
        { "touch.caution", "Осторожность (касание)" },
    };

    // -------------------------------------------------------------------------
    // Japanese (日本語)
    // -------------------------------------------------------------------------
    t["japanese"] = {
        { "setting.display.frame_rate.title", "フレームレート" },
        { "setting.display.frame_rate.help", "ミッションのフレームレートです。メニュー、ハブ、ロード後のシーンは30fpsのままです。ミッションのHUDとポーズメニューは高いフレームレートでより速く動きます。再起動で適用されます。" },
        { "setting.audio.effects.title", "音響効果（リバーブ、フェード）" },
        { "setting.audio.effects.help", "ゲームが求める通りにリバーブとフェードアウトを適用します（オフ：以前のビルドの乾いた音、比較用）。ゲーム起動時に読み込まれます。" },
        { "setting.game.language.title", "言語" },
        { "setting.game.language.help", "ゲームテキストと Vitaダイアログの言語です。選べる言語はエディションによって異なります。再起動で適用されます。" },
        { "setting.game.skip_intro.title", "起動時のロゴをスキップ" },
        { "setting.game.skip_intro.help", "起動時の会社ロゴをスキップし、ロード画面の直後にオープニング映像へ進みます（Vitaと同様にStartでスキップできます）。" },
        { "setting.game.left_stick_sensitivity.title", "左スティックの感度" },
        { "setting.game.left_stick_sensitivity.help", "左スティック（移動）の反応の強さを調整します。即時反映されます。" },
        { "setting.game.right_stick_sensitivity.title", "右スティックの感度" },
        { "setting.game.right_stick_sensitivity.help", "右スティック（カメラ）の反応の強さを調整します。即時反映されます。" },
        { "setting.cheats.infinite_health.title", "体力自動全回復" },
        { "setting.cheats.infinite_health.help", "ミッション中に体力が減ると、すぐに全回復します。一撃で体力が尽きた場合は倒れることがあります。" },
        { "setting.cheats.infinite_tools.title", "忍具無限" },
        { "setting.cheats.infinite_tools.help", "ミッション中、忍具やアイテムは使用後に補充されます。残りが1個の時は予備が1個追加されます。予備はオフにした時やミッション終了時に消えます。" },
        { "setting.cheats.one_hit_kills.title", "一撃で撃破" },
        { "setting.cheats.one_hit_kills.help", "ミッション中、他のキャラクターは全員一撃で倒れます。体力は1で維持されます。味方がいるミッションでは味方も同じです。" },
        { "setting.cheats.max_money.title", "所持金を最大に" },
        { "setting.cheats.max_money.help", "所持金を9,999,999に保ちます。" },
        { "setting.cheats.max_stats.title", "ステータスを最大に" },
        { "setting.cheats.max_stats.help", "二人のレベルを99、持久力を200、攻撃・防御・zankokuを100、SPを255にします（Apolloのセーブパッチの値）。体力は次のミッションから持久力に追随します。" },
        { "touch.caution", "警戒（タッチ）" },
    };

    return t;
}

} // namespace

const game_frontend::MenuTranslations &menu_translations() {
    static const game_frontend::MenuTranslations translations = build_translations();
    return translations;
}

} // namespace shinobido2
