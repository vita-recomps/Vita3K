// SPDX-License-Identifier: GPL-2.0-or-later

#include "menu_translations.h"

#include <array>

namespace re_nova {
namespace {

// Each language has the same keys, in this order. Shared settings (including
// button labels and menu language) are translated by game-frontend.
constexpr std::array keys{
    "setting.cheats.infinite_hp.title", "setting.cheats.infinite_hp.help",
    "setting.cheats.infinite_gp.title", "setting.cheats.infinite_gp.help",
    "setting.cheats.invincible.title", "setting.cheats.invincible.help",
    "setting.cheats.one_hit_kills.title", "setting.cheats.one_hit_kills.help",
    "setting.cheats.unlimited_healing_items.title", "setting.cheats.unlimited_healing_items.help",
    "setting.cheats.max_gran_energy.title", "setting.cheats.max_gran_energy.help",
    "setting.display.frame_rate.title", "setting.display.frame_rate.help",
    "setting.display.memory_mapping.title", "setting.display.memory_mapping.help",
    "setting.controls.pstv_mode.title", "setting.controls.pstv_mode.help",
    "setting.game.confirm_button.title", "setting.game.confirm_button.help",
    "choice.game.confirm_button.circle", "choice.game.confirm_button.cross",
    "setting.multiplayer.network.title", "setting.multiplayer.network.help",
    "choice.multiplayer.network.local", "choice.multiplayer.network.lan",
    "setting.multiplayer.adapter.title", "setting.multiplayer.adapter.help",
    "choice.multiplayer.adapter.auto", "setting.multiplayer.peers.title",
    "setting.multiplayer.peers.help", "setting.multiplayer.gamepad.title",
    "setting.multiplayer.gamepad.help",
    "notice.template", "notice.unavailable", "notice.source.repatch", "notice.source.installed",
    "notice.build.japanese", "notice.build.v110", "notice.build.v100",
    "notice.build.aug2024", "notice.build.unknown",
};

struct Locale {
    const char *language;
    std::array<const char *, keys.size()> strings;
};

constexpr Locale locales[]{
    { "french", {
        "PV infinis", "Restaure les PV si vous survivez au coup.",
        "GP infinis", "Restaure les GP après utilisation.",
        "Invincible", "Empêche la perte de PV mais pas les réactions aux coups. Recompilez le jeu.",
        "Un coup fatal", "Réduit les PV des ennemis compatibles à 1.",
        "Soins illimités", "Remplit les piles de soins existantes à 10. La sauvegarde conserve les objets.",
        "Énergie Gran maximale", "Fixe le solde à 100 000 000. La sauvegarde conserve ce montant.",
        "Fréquence d’images", "30 IPS sur Vita, ou 60 IPS expérimental avec la mise à jour 1.05.",
        "Mappage mémoire", "Partage de la mémoire du jeu avec la carte graphique. Pris en compte au démarrage.",
        "Commandes PS TV", "Active les commandes PS TV : L2 choisit un emplacement et R2 l’active. L3 change la carte et R3 active la visée libre. Après redémarrage.",
        "Bouton de confirmation", "Confirmer avec Cercle ou Croix dans Nova et les dialogues Vita. Échange aussi leurs actions en jeu. Les icônes restent inchangées. Après redémarrage.",
        "Cercle", "Croix",
        "Réseau", "Jeu ad hoc : local pour les copies sur ce PC, LAN pour plusieurs appareils. Chaque copie a ses propres sauvegardes. Après redémarrage.",
        "Local", "LAN", "Adaptateur réseau", "Interface utilisée en LAN. Auto choisit la route du premier pair ou la route par défaut. Après redémarrage.",
        "Auto", "Pairs (adresse de l’hôte)", "Sur un réseau sans diffusion, saisissez l’adresse de l’hôte ou une liste de pairs séparés par des virgules.",
        "Manette", "0 utilise toute manette de la fenêtre active. 1 à 4 attribue une manette à cette copie, même en arrière-plan.",
        "Au lancement : {build} ({source}). Les modifications des mods prennent effet après redémarrage.",
        "Archive introuvable au lancement. Les modifications des mods prennent effet après redémarrage.",
        "rePatch", "jeu installé", "Japonais (sans patch anglais)", "Arks-Layer v1.1.0", "Arks-Layer 1.0 (v1.0.1)", "Arks-Layer août 2024 (mise à jour conseillée)", "Version d’archive inconnue",
    } },
    { "spanish", {
        "PV infinitos", "Restaura los PV si sobrevives al golpe.",
        "GP infinitos", "Recupera los GP tras usarlos.",
        "Invencible", "Evita perder PV, pero no los efectos de impacto. Requiere recompilar el juego.",
        "Un golpe mortal", "Reduce a 1 los PV de los enemigos compatibles.",
        "Curación ilimitada", "Rellena hasta 10 las pilas de curación existentes. El cambio se guarda.",
        "Energía Gran máxima", "Fija el saldo en 100 000 000. El cambio se guarda.",
        "Tasa de fotogramas", "30 FPS como en Vita o 60 FPS experimentales con la actualización 1.05.",
        "Asignación de memoria", "Cómo se comparte la memoria del juego con la tarjeta gráfica. Se aplica al iniciar.",
        "Controles PS TV", "Activa los controles PS TV: L2 elige una ranura y R2 la activa. L3 cambia el mapa y R3 activa la puntería libre. Requiere reinicio.",
        "Botón de confirmación", "Confirma con Círculo o Cruz en Nova y los diálogos de Vita. También intercambia sus acciones en el juego. Los iconos no cambian. Requiere reinicio.",
        "Círculo", "Cruz",
        "Red", "Juego ad hoc: local para copias en este PC, LAN para varios dispositivos. Cada copia tiene sus propias partidas. Requiere reinicio.",
        "Local", "LAN", "Adaptador de red", "Interfaz para jugar por LAN. Auto usa la ruta al primer compañero o la ruta predeterminada. Requiere reinicio.",
        "Auto", "Pares (dirección del anfitrión)", "En redes sin difusión, introduce la dirección del anfitrión o una lista de pares separados por comas.",
        "Mando", "0 usa cualquier mando de la ventana activa. 1 a 4 asigna un mando a esta copia, incluso en segundo plano.",
        "Al iniciar: {build} ({source}). Los cambios de mods se aplican tras reiniciar.",
        "El archivo no estaba disponible al iniciar. Los cambios de mods se aplican tras reiniciar.",
        "rePatch", "juego instalado", "Japonés (sin parche inglés)", "Arks-Layer v1.1.0", "Arks-Layer 1.0 (v1.0.1)", "Arks-Layer agosto de 2024 (se recomienda actualizar)", "Versión de archivo desconocida",
    } },
    { "german", {
        "Unbegrenzte LP", "Füllt LP nach nicht tödlichen Treffern auf.",
        "Unbegrenzte GP", "Füllt verbrauchte GP auf.",
        "Unverwundbar", "Verhindert LP-Verlust, aber keine Trefferreaktionen. Spiel neu kompilieren.",
        "Ein Treffer genügt", "Setzt die LP unterstützter Gegner auf 1.",
        "Unbegrenzte Heilmittel", "Füllt vorhandene Heilmittelstapel auf 10 auf. Die Änderung wird mitgespeichert.",
        "Maximale Gran-Energie", "Setzt den Vorrat auf 100 Millionen. Die Änderung wird mitgespeichert.",
        "Bildrate", "30 FPS wie auf der Vita oder experimentelle 60 FPS mit Update 1.05.",
        "Speicherzuordnung", "Teilt den Spielspeicher mit der Grafikkarte. Wird beim Start gelesen.",
        "PS-TV-Steuerung", "Aktiviert PS-TV-Steuerung: L2 wählt einen Platz, R2 aktiviert ihn. L3 wechselt die Karte, R3 aktiviert freies Zielen. Nach Neustart.",
        "Bestätigungstaste", "Mit Kreis oder Kreuz in Nova und Vita-Dialogen bestätigen. Tauscht auch die Aktionen im Spiel. Symbole bleiben gleich. Nach Neustart.",
        "Kreis", "Kreuz",
        "Netzwerk", "Ad-hoc-Spiel: Lokal für Kopien auf diesem PC, LAN für mehrere Geräte. Jede Kopie hat eigene Spielstände. Nach Neustart.",
        "Lokal", "LAN", "Netzwerkadapter", "Schnittstelle für LAN. Auto nutzt die Route zum ersten Partner oder die Standardroute. Nach Neustart.",
        "Auto", "Teilnehmer (Hostadresse)", "Ohne Broadcast die Hostadresse oder durch Kommas getrennte Adressen eingeben.",
        "Gamepad", "0 nutzt jedes Gamepad im aktiven Fenster. 1 bis 4 weist dieser Kopie ein Gamepad zu, auch im Hintergrund.",
        "Beim Start: {build} ({source}). Änderungen an Mods gelten nach Neustart.",
        "Archiv beim Start nicht verfügbar. Änderungen an Mods gelten nach Neustart.",
        "rePatch", "installiertes Spiel", "Japanisch (ohne englischen Patch)", "Arks-Layer v1.1.0", "Arks-Layer 1.0 (v1.0.1)", "Arks-Layer August 2024 (Update empfohlen)", "Unbekannte Archivversion",
    } },
    { "italian", {
        "PV infiniti", "Ripristina i PV se sopravvivi al colpo.",
        "GP infiniti", "Ripristina i GP dopo l’uso.",
        "Invincibile", "Impedisce la perdita di PV ma non le reazioni ai colpi. Ricompila il gioco.",
        "Un colpo letale", "Riduce a 1 i PV dei nemici supportati.",
        "Cure illimitate", "Porta a 10 le scorte di cure esistenti. Il salvataggio conserva la modifica.",
        "Energia Gran massima", "Imposta il saldo a 100 milioni. Il salvataggio conserva la modifica.",
        "Frequenza fotogrammi", "30 FPS come su Vita o 60 FPS sperimentali con l’aggiornamento 1.05.",
        "Mappatura memoria", "Come la memoria del gioco è condivisa con la scheda grafica. Letta all’avvio.",
        "Comandi PS TV", "Attiva i comandi PS TV: L2 sceglie uno slot, R2 lo attiva. L3 cambia mappa e R3 attiva la mira libera. Dopo il riavvio.",
        "Tasto di conferma", "Conferma con Cerchio o Croce in Nova e nei dialoghi Vita. Scambia anche le azioni in gioco. Le icone restano uguali. Dopo il riavvio.",
        "Cerchio", "Croce",
        "Rete", "Gioco ad hoc: locale per copie su questo PC, LAN per più dispositivi. Ogni copia ha salvataggi propri. Dopo il riavvio.",
        "Locale", "LAN", "Scheda di rete", "Interfaccia per la LAN. Auto usa la rotta verso il primo peer o quella predefinita. Dopo il riavvio.",
        "Auto", "Peer (indirizzo host)", "Sulle reti senza broadcast, inserisci l’indirizzo dell’host o un elenco di peer separati da virgole.",
        "Controller", "0 usa qualsiasi controller nella finestra attiva. Da 1 a 4 assegna un controller a questa copia, anche in background.",
        "All’avvio: {build} ({source}). Le modifiche ai mod richiedono un riavvio.",
        "Archivio non disponibile all’avvio. Le modifiche ai mod richiedono un riavvio.",
        "rePatch", "gioco installato", "Giapponese (senza patch inglese)", "Arks-Layer v1.1.0", "Arks-Layer 1.0 (v1.0.1)", "Arks-Layer agosto 2024 (aggiornamento consigliato)", "Versione archivio sconosciuta",
    } },
    { "portuguese", {
        "PV infinitos", "Recupera os PV se você sobreviver ao golpe.",
        "GP infinitos", "Recupera os GP após o uso.",
        "Invencível", "Evita perder PV, mas não as reações a golpes. Recompile o jogo.",
        "Um golpe fatal", "Reduz os PV dos inimigos compatíveis para 1.",
        "Cura ilimitada", "Completa as pilhas existentes de cura até 10. A alteração é salva.",
        "Energia Gran máxima", "Define o saldo em 100 milhões. A alteração é salva.",
        "Taxa de quadros", "30 FPS como no Vita ou 60 FPS experimentais com a atualização 1.05.",
        "Mapeamento de memória", "Como a memória do jogo é compartilhada com a placa de vídeo. Lido na inicialização.",
        "Controles PS TV", "Ativa os controles PS TV: L2 escolhe uma posição e R2 a ativa. L3 muda o mapa e R3 ativa a mira livre. Após reiniciar.",
        "Botão de confirmação", "Confirme com Círculo ou Cruz no Nova e nos diálogos do Vita. Também troca as ações no jogo. Os ícones não mudam. Após reiniciar.",
        "Círculo", "Cruz",
        "Rede", "Jogo ad hoc: local para cópias neste PC, LAN para vários dispositivos. Cada cópia tem seus próprios saves. Após reiniciar.",
        "Local", "LAN", "Adaptador de rede", "Interface para LAN. Auto usa a rota ao primeiro par ou a rota padrão. Após reiniciar.",
        "Auto", "Pares (endereço do anfitrião)", "Em redes sem broadcast, informe o endereço do anfitrião ou uma lista de pares separados por vírgulas.",
        "Controle", "0 usa qualquer controle na janela ativa. De 1 a 4 atribui um controle a esta cópia, mesmo em segundo plano.",
        "Na inicialização: {build} ({source}). Alterações nos mods exigem reinício.",
        "Arquivo indisponível na inicialização. Alterações nos mods exigem reinício.",
        "rePatch", "jogo instalado", "Japonês (sem patch em inglês)", "Arks-Layer v1.1.0", "Arks-Layer 1.0 (v1.0.1)", "Arks-Layer agosto de 2024 (atualização recomendada)", "Versão do arquivo desconhecida",
    } },
    { "chinese_t", {
        "無限 HP", "受到非致命傷害後回滿 HP。",
        "無限 GP", "消耗後回滿 GP。",
        "無敵", "防止 HP 減少，但仍有受擊反應。需重新編譯遊戲。",
        "一擊必殺", "將支援的敵人 HP 降至 1。",
        "無限恢復道具", "將持有的各類恢復道具補至 10 個。存檔會保留變更。",
        "Gran 能量最大化", "設為一億。存檔會保留變更。",
        "影格率", "與 Vita 相同的 30 FPS，或更新 1.05 的實驗性 60 FPS。",
        "記憶體映射", "遊戲記憶體與顯示卡共享的方式。啟動時讀取。",
        "PS TV 操作", "啟用 PS TV 操作：L2 選擇欄位，R2 啟用。L3 切換地圖，R3 切換自由瞄準。重新啟動後生效。",
        "確認按鈕", "在 Nova 與 Vita 對話框中使用圓圈或叉叉確認，也會交換遊戲中的動作。圖示不變。重新啟動後生效。",
        "圓圈", "叉叉",
        "網路", "Ad Hoc：本機用於此電腦的多個副本，LAN 用於多部裝置。各副本有獨立存檔。重新啟動後生效。",
        "本機", "LAN", "網路介面卡", "LAN 使用的介面。自動選擇通往第一個對等端的路由或預設路由。重新啟動後生效。",
        "自動", "對等端（主機位址）", "無廣播的網路可輸入主機位址或以逗號分隔的對等端清單。",
        "控制器", "0 使用作用中視窗的任何控制器。1 至 4 將控制器指定給此副本，即使視窗在背景也有效。",
        "啟動時：{build}（{source}）。模組變更需重新啟動。",
        "啟動時無法讀取封存檔。模組變更需重新啟動。",
        "rePatch", "已安裝的遊戲", "日文（無英文修補）", "Arks-Layer v1.1.0", "Arks-Layer 1.0（v1.0.1）", "Arks-Layer 2024 年 8 月版（建議更新）", "未知封存檔版本",
    } },
    { "chinese_s", {
        "无限 HP", "受到非致命伤害后回满 HP。",
        "无限 GP", "消耗后回满 GP。",
        "无敌", "防止 HP 减少，但仍有受击反应。需要重新编译游戏。",
        "一击必杀", "将支持的敌人 HP 降至 1。",
        "无限恢复道具", "将已有的各类恢复道具补至 10 个。存档会保留更改。",
        "Gran 能量最大化", "设为一亿。存档会保留更改。",
        "帧率", "与 Vita 相同的 30 FPS，或更新 1.05 的实验性 60 FPS。",
        "内存映射", "游戏内存与显卡共享的方式。启动时读取。",
        "PS TV 操作", "启用 PS TV 操作：L2 选择栏位，R2 启用。L3 切换地图，R3 切换自由瞄准。重启后生效。",
        "确认按钮", "在 Nova 和 Vita 对话框中使用圆圈或叉号确认，也会交换游戏中的动作。图标不变。重启后生效。",
        "圆圈", "叉号",
        "网络", "Ad Hoc：本地用于此电脑上的多个副本，LAN 用于多台设备。每个副本有独立存档。重启后生效。",
        "本地", "LAN", "网络适配器", "LAN 使用的接口。自动选择到第一个对等端的路由或默认路由。重启后生效。",
        "自动", "对等端（主机地址）", "无广播的网络可输入主机地址或用逗号分隔的对等端列表。",
        "手柄", "0 使用活动窗口的任意手柄。1 至 4 将手柄分配给此副本，即使窗口在后台也有效。",
        "启动时：{build}（{source}）。模组更改需重启。",
        "启动时无法读取归档文件。模组更改需重启。",
        "rePatch", "已安装的游戏", "日文（无英文补丁）", "Arks-Layer v1.1.0", "Arks-Layer 1.0（v1.0.1）", "Arks-Layer 2024 年 8 月版（建议更新）", "未知归档版本",
    } },
    { "korean", {
        "무한 HP", "치명상이 아니면 HP를 모두 회복합니다.",
        "무한 GP", "사용한 GP를 회복합니다.",
        "무적", "HP 감소를 막지만 피격 동작은 유지됩니다. 게임을 다시 컴파일하세요.",
        "일격 필살", "지원되는 적의 HP를 1로 낮춥니다.",
        "회복 아이템 무제한", "보유 중인 회복 아이템을 종류별로 10개까지 채웁니다. 저장하면 유지됩니다.",
        "그랑 에너지 최대", "1억으로 설정합니다. 저장하면 유지됩니다.",
        "프레임 속도", "Vita와 같은 30 FPS 또는 업데이트 1.05의 실험적 60 FPS입니다.",
        "메모리 매핑", "게임 메모리를 그래픽 카드와 공유하는 방식입니다. 시작할 때 적용됩니다.",
        "PS TV 조작", "PS TV 조작을 켭니다. L2로 슬롯을 고르고 R2로 사용합니다. L3는 지도, R3는 자유 조준을 전환합니다. 재시작 후 적용됩니다.",
        "확인 버튼", "Nova와 Vita 대화상자에서 원 또는 X로 확인합니다. 게임 내 동작도 교환됩니다. 아이콘은 그대로입니다. 재시작 후 적용됩니다.",
        "원", "X",
        "네트워크", "애드혹 플레이: 로컬은 이 PC의 복사본, LAN은 여러 기기용입니다. 각 복사본은 별도 저장 데이터를 사용합니다. 재시작 후 적용됩니다.",
        "로컬", "LAN", "네트워크 어댑터", "LAN 인터페이스입니다. 자동은 첫 피어로 가는 경로나 기본 경로를 사용합니다. 재시작 후 적용됩니다.",
        "자동", "피어(호스트 주소)", "브로드캐스트가 없는 네트워크에서는 호스트 주소나 쉼표로 구분한 피어 목록을 입력하세요.",
        "게임패드", "0은 활성 창에서 모든 게임패드를 사용합니다. 1~4는 백그라운드에서도 이 복사본에 게임패드를 할당합니다.",
        "시작 시: {build} ({source}). 모드 변경은 재시작 후 적용됩니다.",
        "시작 시 아카이브를 읽을 수 없었습니다. 모드 변경은 재시작 후 적용됩니다.",
        "rePatch", "설치된 게임", "일본어(영어 패치 없음)", "Arks-Layer v1.1.0", "Arks-Layer 1.0(v1.0.1)", "Arks-Layer 2024년 8월(업데이트 권장)", "알 수 없는 아카이브 버전",
    } },
    { "russian", {
        "Бесконечные HP", "Восстанавливает HP после несмертельного удара.",
        "Бесконечные GP", "Восполняет потраченные GP.",
        "Неуязвимость", "Защищает от потери HP, но не от реакции на удар. Требуется перекомпиляция игры.",
        "Убийство с одного удара", "Снижает HP поддерживаемых врагов до 1.",
        "Бесконечное лечение", "Пополняет имеющиеся стопки лечебных предметов до 10. Изменение сохраняется.",
        "Максимум энергии Gran", "Устанавливает 100 миллионов. Изменение сохраняется.",
        "Частота кадров", "30 FPS как на Vita или экспериментальные 60 FPS с обновлением 1.05.",
        "Отображение памяти", "Способ совместного использования памяти игры и видеокарты. Читается при запуске.",
        "Управление PS TV", "Включает управление PS TV: L2 выбирает ячейку, R2 активирует её. L3 меняет карту, R3 включает свободный прицел. После перезапуска.",
        "Кнопка подтверждения", "Подтверждение кругом или крестом в Nova и диалогах Vita. Действия в игре тоже меняются местами. Значки остаются прежними. После перезапуска.",
        "Круг", "Крест",
        "Сеть", "Игра Ad Hoc: локально для копий на этом ПК, LAN для нескольких устройств. У каждой копии свои сохранения. После перезапуска.",
        "Локально", "LAN", "Сетевой адаптер", "Интерфейс для LAN. Авто выбирает маршрут к первому узлу или маршрут по умолчанию. После перезапуска.",
        "Авто", "Узлы (адрес хозяина)", "В сети без широковещательной рассылки укажите адрес хозяина или список узлов через запятую.",
        "Геймпад", "0 использует любой геймпад в активном окне. 1–4 назначает геймпад этой копии даже в фоне.",
        "При запуске: {build} ({source}). Изменения модов вступят в силу после перезапуска.",
        "Архив недоступен при запуске. Изменения модов вступят в силу после перезапуска.",
        "rePatch", "установленная игра", "Японский (без английского патча)", "Arks-Layer v1.1.0", "Arks-Layer 1.0 (v1.0.1)", "Arks-Layer август 2024 (рекомендуется обновление)", "Неизвестная версия архива",
    } },
    { "japanese", {
        "HP 無限", "即死しない限り HP が全回復します。",
        "GP 無限", "消費した GP を回復します。",
        "無敵", "HP の減少を防ぎます。被弾動作は残ります。ゲームの再コンパイルが必要です。",
        "一撃必殺", "対応する敵の HP を 1 にします。",
        "回復アイテム無限", "所持している回復アイテムを各 10 個に補充します。セーブすると残ります。",
        "グランエナジー最大", "1 億に設定します。セーブすると残ります。",
        "フレームレート", "Vita と同じ 30 FPS、またはアップデート 1.05 の実験的な 60 FPS。",
        "メモリマッピング", "ゲームのメモリを GPU と共有する方式です。起動時に読み込みます。",
        "PS TV 操作", "PS TV 操作を有効にします。L2 で枠を選び、R2 で使用します。L3 でマップ切替、R3 でフリーエイム切替。再起動後に反映されます。",
        "決定ボタン", "Nova と Vita のダイアログで○か×を決定に使います。ゲーム内の動作も交換します。アイコンは変わりません。再起動後に反映されます。",
        "○", "×",
        "ネットワーク", "アドホック通信：ローカルは同じ PC の複数起動、LAN は複数の端末用です。各コピーのセーブは独立しています。再起動後に反映されます。",
        "ローカル", "LAN", "ネットワークアダプター", "LAN で使うインターフェースです。自動では最初の相手への経路か既定の経路を使います。再起動後に反映されます。",
        "自動", "接続先（ホストのアドレス）", "ブロードキャストが使えないネットワークでは、ホストのアドレスか接続先をコンマ区切りで入力します。",
        "ゲームパッド", "0 はアクティブなウィンドウの全パッドを使用します。1～4 はバックグラウンドでもこのコピーにパッドを割り当てます。",
        "起動時：{build}（{source}）。MOD の変更は再起動後に反映されます。",
        "起動時にアーカイブを読み込めませんでした。MOD の変更は再起動後に反映されます。",
        "rePatch", "インストール済みゲーム", "日本語（英語パッチなし）", "Arks-Layer v1.1.0", "Arks-Layer 1.0（v1.0.1）", "Arks-Layer 2024年8月版（更新推奨）", "不明なアーカイブ版",
    } },
};

} // namespace

const game_frontend::MenuTranslations &menu_translations() {
    static const auto translations = [] {
        game_frontend::MenuTranslations result;
        for (const auto &locale : locales)
            for (size_t i = 0; i < keys.size(); ++i)
                result[locale.language].emplace(keys[i], locale.strings[i]);
        return result;
    }();
    return translations;
}

std::string set_patch_notice(game_frontend::MenuTranslations &translations,
    std::uintmax_t archive_size, bool from_repatch, bool available) {
    const char *build = archive_size == 154735600 ? "japanese"
        : archive_size == 239715792 ? "v110"
        : archive_size == 233072176 ? "v100"
        : archive_size == 232657896 ? "aug2024" : "unknown";
    for (const auto &locale : locales) {
        auto &table = translations[locale.language];
        const auto get = [&](const std::string &key) -> const std::string & { return table.at(key); };
        table["setting.game.repatch.help"] = available
            ? game_frontend::format_menu_string(get("notice.template"), {
                { "build", get(std::string("notice.build.") + build) },
                { "source", get(from_repatch ? "notice.source.repatch" : "notice.source.installed") } })
            : get("notice.unavailable");
    }
    if (!available)
        return "The patch archive was unavailable at launch. Changes to mod loading apply after restart.";
    const char *label = archive_size == 154735600 ? "Japanese (no English patch)"
        : archive_size == 239715792 ? "Arks-Layer v1.1.0"
        : archive_size == 233072176 ? "Arks-Layer 1.0 (v1.0.1 download)"
        : archive_size == 232657896 ? "Arks-Layer August 2024 (update recommended)" : "Unknown archive build";
    return std::string(label) + " from " + (from_repatch ? "rePatch" : "the installed game")
        + " at launch. Changes to mod loading apply after restart.";
}

} // namespace re_nova
