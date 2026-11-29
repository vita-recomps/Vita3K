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

namespace ss_delta {

namespace {

game_frontend::MenuTranslations build_translations() {
    game_frontend::MenuTranslations t;

    // -------------------------------------------------------------------------
    // French (Français) — US (PCSA00152) & EU (PCSF00532)
    // -------------------------------------------------------------------------
    t["french"] = {
        { "setting.display.full_3d.title", "Résolution 3D native" },
        { "setting.display.full_3d.help", "Résolution 3D interne : 0.5x (480x272), 0.75x (720x408, comme sur Vita) ou 1x (960x544). L'interface suit la résolution générale. Redémarrez pour appliquer." },
        { "setting.display.frame_rate.title", "Fréquence d'images" },
        { "setting.display.frame_rate.help", "60 ips par défaut, 30 comme sur Vita. 40 pour écrans 40/80/120 Hz, 45 pour 90 Hz (ou VRR). 90/120 avec écran adapté ou VSync désactivée." },

        { "setting.game.dlc.title", "Contenus téléchargeables (DLC)" },
        { "setting.game.dlc.help", "Débloque les contenus additionnels (tenues, capuches, pactes additionnels et d'un autre monde, cadeaux PSN et emplacements de Page vierge)." },
        { "setting.game.japan_raiments.title", "Tenues exclusives Japon" },
        { "setting.game.japan_raiments.help", "Avec DLC activé, ajoute les tenues exclusives au Japon : Sylvan et Benkei. Elles restent dans la sauvegarde une fois enregistrée." },
        { "setting.game.spirits_offerings.title", "Offrandes des Esprits (original)" },
        { "setting.game.spirits_offerings.help", "Avec DLC activé, ajoute les 20 offrandes de précommande du Soul Sacrifice original via ux0/rePatch/ (Mods rePatch requis). Actif au prochain démarrage." },
        { "setting.game.sortiara_ally.title", "Sortiara comme alliée" },
        { "setting.game.sortiara_ally.help", "Ajoute Sortiara à vos alliés (Portrait > Alliés). Accordée une fois par sauvegarde ; désactiver l'option ne la retire pas ensuite." },
        { "setting.game.skip_intro.title", "Passer les logos d'intro" },
        { "setting.game.skip_intro.help", "Passe l'avertissement santé et les logos au démarrage pour ouvrir directement sur l'écran titre." },
        { "setting.game.pstv_mode.title", "Commandes PS TV" },
        { "setting.game.pstv_mode.help", "Exécute le jeu comme sur PS TV (sans écran tactile) : utilise L2/R2 (gâchettes manette, U/O au clavier) à la place des zones tactiles. Lu au démarrage." },
        { "setting.game.language.title", "Langue" },
        { "setting.game.language.help", "Langue du jeu et des dialogues système. US : EN/FR/ES/PT ; EU : EN/FR/ES/DE/IT ; AS : zh-Hant/zh-Hans/KO. Les packs de langue installés suivent. Lu au démarrage." },
        { "setting.game.left_stick_sensitivity.title", "Sensibilité stick gauche" },
        { "setting.game.left_stick_sensitivity.help", "Réactivité du stick gauche de la manette. Une valeur plus basse adoucit les déplacements. 1 est la valeur par défaut." },
        { "setting.game.right_stick_sensitivity.title", "Sensibilité stick droit" },
        { "setting.game.right_stick_sensitivity.help", "Réactivité du stick droit de la manette. Une valeur plus basse ralentit la rotation de la caméra. 1 est la valeur par défaut." },

        { "setting.cheats.infinite_health.title", "Santé infinie" },
        { "setting.cheats.infinite_health.help", "En quête, votre santé est restaurée au maximum dès qu'elle baisse. Un coup qui la vide d'un seul coup peut encore vous abattre." },
        { "setting.cheats.infinite_offerings.title", "Offrandes illimitées" },
        { "setting.cheats.infinite_offerings.help", "En quête, les offrandes ne s'épuisent jamais : chaque utilisation est aussitôt restituée, même celles déjà détruites." },
        { "setting.cheats.long_offerings.title", "Offrandes durables" },
        { "setting.cheats.long_offerings.help", "Les offrandes à effet prolongé (bras géants, armes, armures, bonus) durent jusqu'à la fin de la quête. Prend effet au prochain lancer." },
        { "setting.cheats.one_hit_kills.title", "Élimination en un coup" },
        { "setting.cheats.one_hit_kills.help", "En quête, vos attaques vainquent les ennemis ordinaires en un coup. Les boss en demandent cinq (plafond interne du jeu)." },
        { "setting.cheats.invincible.title", "Invincible" },
        { "setting.cheats.invincible.help", "Les attaques ennemies ne vous blessent ni ne vous renversent, et les attaques coûtant de la santé sont gratuites. Désactivé, les coups comptent aussitôt." },
        { "setting.cheats.max_lacrima.title", "Lacrima au maximum" },
        { "setting.cheats.max_lacrima.help", "Maintient vos Lacrima à 9 999 999." },
        { "setting.cheats.max_levels.title", "Niveaux au maximum" },
        { "setting.cheats.max_levels.help", "Monte les niveaux de Vie et de Magie à 99. Indisponible tout au début de l'histoire tant que le Portrait masque les niveaux du Bras droit." },

        { "setting.multiplayer.network.title", "Réseau" },
        { "setting.multiplayer.network.help", "Jeu Ad Hoc (Librom, Réseau). local : copies sur ce PC. lan : plusieurs appareils sur le même réseau ou VPN (via Adaptateur et Pairs)." },
        { "choice.multiplayer.network.local", "Local" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "Adaptateur réseau" },
        { "setting.multiplayer.adapter.help", "Interface réseau utilisée pour le jeu Ad Hoc en LAN. Auto choisit celle qui atteint le premier pair, sinon la connexion principale." },
        { "choice.multiplayer.adapter.auto", "Auto" },
        { "setting.multiplayer.peers.title", "Pairs (adresse de l'hôte)" },
        { "setting.multiplayer.peers.help", "En LAN sur VPN (Tailscale, ZeroTier, Radmin VPN) sans diffusion UDP : adresse de l'hôte ou des autres joueurs, séparées par des virgules." },
        { "setting.multiplayer.gamepad.title", "Manette" },
        { "setting.multiplayer.gamepad.help", "0 : toutes les manettes contrôlent la fenêtre active. 1-4 : uniquement cette manette, même fenêtre en arrière-plan (multijoueur sur un PC)." },

        { "touch.black_rite", "Rite noir (tactile)" },
    };

    // -------------------------------------------------------------------------
    // Spanish (Español) — US (PCSA00152) & EU (PCSF00532)
    // -------------------------------------------------------------------------
    t["spanish"] = {
        { "setting.display.full_3d.title", "Resolución 3D nativa" },
        { "setting.display.full_3d.help", "Resolución 3D interna: 0.5x (480x272), 0.75x (720x408, como en Vita) o 1x (960x544). Interfaz y menús siguen la escala general. Reinicia para aplicar." },
        { "setting.display.frame_rate.title", "Tasa de fotogramas" },
        { "setting.display.frame_rate.help", "60 fps por defecto, 30 como en Vita. Usa 40 en pantallas de 40/80/120 Hz, 45 en 90 Hz (o VRR). Usa 90/120 con pantalla acorde o sin VSync." },

        { "setting.game.dlc.title", "Contenidos (DLC)" },
        { "setting.game.dlc.help", "Desbloquea los contenidos adicionales (atuendos, capuchas, pactos adicionales y de otro mundo, regalos de PSN y ranuras de Página en blanco)." },
        { "setting.game.japan_raiments.title", "Atuendos exclusivos de Japón" },
        { "setting.game.japan_raiments.help", "Con DLC activado, añade los atuendos exclusivos de Japón: Sylvan y Benkei. Permanecen en la partida una vez guardada." },
        { "setting.game.spirits_offerings.title", "Ofrendas de los Espíritus" },
        { "setting.game.spirits_offerings.help", "Con DLC activado, añade las 20 ofrendas de reserva del Soul Sacrifice original mediante ux0/rePatch/ (requiere Mods rePatch). Al reiniciar." },
        { "setting.game.sortiara_ally.title", "Sortiara como aliada" },
        { "setting.game.sortiara_ally.help", "Añade a Sortiara a tus aliados (Retratos > Aliados). Se otorga una vez por partida; desactivarlo luego no la quita." },
        { "setting.game.skip_intro.title", "Omitir logos iniciales" },
        { "setting.game.skip_intro.help", "Omite el aviso de salud y los logotipos al arrancar para abrir directamente en la pantalla de título." },
        { "setting.game.pstv_mode.title", "Controles PS TV" },
        { "setting.game.pstv_mode.help", "Ejecuta el juego como en PS TV (sin táctil): usa L2/R2 (gatillos del mando, U/O en teclado) donde Vita pide tocar la pantalla. Se lee al iniciar." },
        { "setting.game.language.title", "Idioma" },
        { "setting.game.language.help", "Idioma del juego y diálogos del sistema. US: EN/FR/ES/PT; EU: EN/FR/ES/DE/IT; AS: zh-Hant/zh-Hans/KO. Los paquetes de idioma siguen detrás. Al iniciar." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. stick izquierdo" },
        { "setting.game.left_stick_sensitivity.help", "Respuesta del stick izquierdo del mando. Valores más bajos suavizan el movimiento. 1 es el valor predeterminado." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. stick derecho" },
        { "setting.game.right_stick_sensitivity.help", "Respuesta del stick derecho del mando. Valores más bajos frenan el giro de cámara. 1 es el valor predeterminado." },

        { "setting.cheats.infinite_health.title", "Salud infinita" },
        { "setting.cheats.infinite_health.help", "En misiones, tu salud se rellena al máximo en cuanto baja. Un golpe que la agote de una vez aún puede derribarte." },
        { "setting.cheats.infinite_offerings.title", "Ofrendas ilimitadas" },
        { "setting.cheats.infinite_offerings.help", "En misiones, las ofrendas no se gastan: cada uso se devuelve al instante, incluidas las ya rotas." },
        { "setting.cheats.long_offerings.title", "Ofrendas duraderas" },
        { "setting.cheats.long_offerings.help", "Las ofrendas de efecto temporal (brazos gigantes, armas, armaduras, mejoras) duran hasta el fin de la misión. Cuenta desde el próximo uso." },
        { "setting.cheats.one_hit_kills.title", "Derrotar de un golpe" },
        { "setting.cheats.one_hit_kills.help", "En misiones, tus ataques vencen a enemigos comunes de un golpe. Los jefes requieren cinco (límite interno del juego)." },
        { "setting.cheats.invincible.title", "Invencible" },
        { "setting.cheats.invincible.help", "Los ataques enemigos no te dañan ni te derriban, y los ataques que consumen salud no cuestan nada. Al desactivarlo, los golpes vuelven a contar." },
        { "setting.cheats.max_lacrima.title", "Lacrima al máximo" },
        { "setting.cheats.max_lacrima.help", "Mantiene tu Lacrima en 9.999.999." },
        { "setting.cheats.max_levels.title", "Niveles al máximo" },
        { "setting.cheats.max_levels.help", "Sube los niveles de Vida y Magia a 99. Aún no disponible al principio de la historia mientras Retratos oculta los niveles del Brazo Derecho." },

        { "setting.multiplayer.network.title", "Red" },
        { "setting.multiplayer.network.help", "Juego Ad Hoc (Librom, Red). local: copias en este PC. lan: equipos en la misma red o VPN (mediante Adaptador y Pares)." },
        { "choice.multiplayer.network.local", "Local" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "Adaptador de red" },
        { "setting.multiplayer.adapter.help", "Adaptador usado para el juego Ad Hoc en LAN. Auto elige el que alcanza al primer par o la conexión principal." },
        { "choice.multiplayer.adapter.auto", "Auto" },
        { "setting.multiplayer.peers.title", "Pares (dirección del host)" },
        { "setting.multiplayer.peers.help", "En LAN por VPN (Tailscale, ZeroTier, Radmin VPN) sin difusión UDP: dirección del anfitrión o de otros jugadores, separadas por comas." },
        { "setting.multiplayer.gamepad.title", "Mando" },
        { "setting.multiplayer.gamepad.help", "0: todos los mandos controlan la ventana activa. 1-4: solo ese mando, incluso en segundo plano (dos jugadores en un PC)." },

        { "touch.black_rite", "Rito Negro (táctil)" },
    };

    // -------------------------------------------------------------------------
    // German (Deutsch) — EU (PCSF00532)
    // -------------------------------------------------------------------------
    t["german"] = {
        { "setting.display.full_3d.title", "Native 3D-Auflösung" },
        { "setting.display.full_3d.help", "Interne 3D-Auflösung: 0.5x (480x272), 0.75x (720x408, wie auf der Vita) oder 1x (960x544). HUD und Menüs folgen der allgemeinen Auflösung. Neustart nötig." },
        { "setting.display.frame_rate.title", "Bildrate" },
        { "setting.display.frame_rate.help", "Standard 60 fps, 30 wie auf der Vita. 40 für 40/80/120 Hz, 45 für 90 Hz (oder VRR). 90/120 mit passendem Bildschirm oder ohne VSync." },

        { "setting.game.dlc.title", "Erweiterungen (DLC)" },
        { "setting.game.dlc.help", "Schaltet Add-ons frei (Gewänder, Kapuzen, Zusatz- und Anderwelt-Pakte, PSN-Geschenke und die gesperrten Blankoseiten-Plätze)." },
        { "setting.game.japan_raiments.title", "Japan-exklusive Gewänder" },
        { "setting.game.japan_raiments.help", "Mit aktiviertem DLC werden auch die japanischen Gewänder Sylvan und Benkei freigeschaltet. Sie bleiben im Spielstand erhalten." },
        { "setting.game.spirits_offerings.title", "Geister-Opfergaben (Original)" },
        { "setting.game.spirits_offerings.help", "Mit DLC werden auch die 20 Vorbesteller-Opfergaben aus dem ersten Soul Sacrifice über ux0/rePatch/ aktiviert (Mods rePatch nötig). Ab Neustart." },
        { "setting.game.sortiara_ally.title", "Sortiara als Verbündete" },
        { "setting.game.sortiara_ally.help", "Fügt Sortiara deinen Verbündeten hinzu (Porträt > Verbündete). Einmal pro Spielstand; späteres Abschalten entfernt sie nicht." },
        { "setting.game.skip_intro.title", "Intro-Logos überspringen" },
        { "setting.game.skip_intro.help", "Überspringt Gesundheitswarnung und Firmenlogos beim Start und öffnet direkt den Titelbildschirm." },
        { "setting.game.pstv_mode.title", "PS-TV-Steuerung" },
        { "setting.game.pstv_mode.help", "Läuft als PS TV ohne Touchscreen: nutzt L2/R2 (Trigger am Gamepad, U/O auf Tastatur) statt Touch-Eingaben. Gilt beim Spielstart." },
        { "setting.game.language.title", "Sprache" },
        { "setting.game.language.help", "Spiel- und Systemdialogsprache. US: EN/FR/ES/PT; EU: EN/FR/ES/DE/IT; AS: zh-Hant/zh-Hans/KO. Installierte Sprachpakete folgen danach. Gilt beim Start." },
        { "setting.game.left_stick_sensitivity.title", "Linker Stick Empfindlichk." },
        { "setting.game.left_stick_sensitivity.help", "Ansprechverhalten des linken Gamepad-Sticks. Niedrigere Werte dämpfen Bewegungen. 1 ist der Standard." },
        { "setting.game.right_stick_sensitivity.title", "Rechter Stick Empfindlichk." },
        { "setting.game.right_stick_sensitivity.help", "Ansprechverhalten des rechten Gamepad-Sticks. Niedrigere Werte verlangsamen die Kameradrehung. 1 ist der Standard." },

        { "setting.cheats.infinite_health.title", "Unendlich Gesundheit" },
        { "setting.cheats.infinite_health.help", "In Quests wird deine Gesundheit sofort wieder voll aufgefüllt. Ein Treffer, der sie komplett auf einmal abzieht, kann dich noch besiegen." },
        { "setting.cheats.infinite_offerings.title", "Unbegrenzte Opfergaben" },
        { "setting.cheats.infinite_offerings.help", "In Quests verbrauchen sich Opfergaben nicht: Jeder Einsatz wird sofort erstattet, auch bereits zerbrochene." },
        { "setting.cheats.long_offerings.title", "Dauerhafte Opfergaben" },
        { "setting.cheats.long_offerings.help", "Zeitlich begrenzte Opfergaben (Riesenarme, Waffen, Rüstungen, Buffs) halten bis zum Quest-Ende. Gilt ab dem nächsten Einsatz." },
        { "setting.cheats.one_hit_kills.title", "Ein-Treffer-Siege" },
        { "setting.cheats.one_hit_kills.help", "In Quests besiegen deine Angriffe normale Gegner mit einem Treffer. Bosse benötigen fünf (internes Schadenslimit des Spiels)." },
        { "setting.cheats.invincible.title", "Unverwundbar" },
        { "setting.cheats.invincible.help", "Gegnerische Angriffe verursachen weder Schaden noch Rückstoß, und Lebens-kostende Angriffe sind kostenlos. Aus: Treffer zählen sofort wieder." },
        { "setting.cheats.max_lacrima.title", "Maximale Lacrima" },
        { "setting.cheats.max_lacrima.help", "Hält Lacrima dauerhaft auf 9.999.999." },
        { "setting.cheats.max_levels.title", "Maximale Stufen" },
        { "setting.cheats.max_levels.help", "Setzt Lebens- und Magiestufe auf 99. Ganz zu Beginn der Story noch nicht verfügbar, solange das Porträt die Armstufen verbirgt." },

        { "setting.multiplayer.network.title", "Netzwerk" },
        { "setting.multiplayer.network.help", "Ad-Hoc-Spiel (Librom, Netzwerk). local: Instanzen auf diesem PC. lan: mehrere Geräte im Netzwerk oder VPN (über Adapter und Peers)." },
        { "choice.multiplayer.network.local", "Lokal" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "Netzwerkadapter" },
        { "setting.multiplayer.adapter.help", "Netzwerkadapter für Ad-Hoc-LAN. Auto wählt den Adapter zum ersten Peer oder sonst die Standardverbindung." },
        { "choice.multiplayer.adapter.auto", "Auto" },
        { "setting.multiplayer.peers.title", "Peers (Host-Adresse)" },
        { "setting.multiplayer.peers.help", "Für LAN über VPN (Tailscale, ZeroTier, Radmin VPN) ohne Broadcasts: Host-Adresse oder Mitspieler-Adressen, durch Kommas getrennt." },
        { "setting.multiplayer.gamepad.title", "Gamepad" },
        { "setting.multiplayer.gamepad.help", "0: Jedes Gamepad steuert das aktive Fenster. 1-4: nur dieses Gamepad, auch im Hintergrund (mehrere Spieler an einem PC)." },

        { "touch.black_rite", "Schwarzer Ritus (Touch)" },
    };

    // -------------------------------------------------------------------------
    // Italian (Italiano) — EU (PCSF00532)
    // -------------------------------------------------------------------------
    t["italian"] = {
        { "setting.display.full_3d.title", "Risoluzione 3D nativa" },
        { "setting.display.full_3d.help", "Risoluzione 3D interna: 0.5x (480x272), 0.75x (720x408, come su Vita) o 1x (960x544). HUD e menu seguono la scala generale. Riavvia per applicare." },
        { "setting.display.frame_rate.title", "Frame rate" },
        { "setting.display.frame_rate.help", "60 fps predefiniti, 30 come su Vita. 40 per schermi 40/80/120 Hz, 45 per 90 Hz (o VRR). 90/120 con schermo adatto o VSync disattivo." },

        { "setting.game.dlc.title", "Contenuti aggiuntivi (DLC)" },
        { "setting.game.dlc.help", "Sblocca i contenuti aggiuntivi (vesti, cappucci, patti aggiuntivi e ultraterreni, doni PSN e gli slot della Pagina bianca)." },
        { "setting.game.japan_raiments.title", "Vesti esclusive Giappone" },
        { "setting.game.japan_raiments.help", "Con DLC attivo, aggiunge anche le vesti esclusive del Giappone: Sylvan e Benkei. Restano nel salvataggio una volta salvato." },
        { "setting.game.spirits_offerings.title", "Offerte degli Spiriti (orig.)" },
        { "setting.game.spirits_offerings.help", "Con DLC attivo, aggiunge le 20 offerte preordine del primo Soul Sacrifice tramite ux0/rePatch/ (richiede Mod rePatch). Al riavvio." },
        { "setting.game.sortiara_ally.title", "Sortiara come alleata" },
        { "setting.game.sortiara_ally.help", "Aggiunge Sortiara ai tuoi alleati (Ritratto > Alleati). Assegnata una volta per salvataggio; disattivarla poi non la rimuove." },
        { "setting.game.skip_intro.title", "Salta loghi iniziali" },
        { "setting.game.skip_intro.help", "Salta l'avviso sulla salute e i loghi all'avvio aprendo direttamente la schermata del titolo." },
        { "setting.game.pstv_mode.title", "Comandi PS TV" },
        { "setting.game.pstv_mode.help", "Esegue il gioco come su PS TV (senza touch): usa L2/R2 (grilletti del controller, U/O su tastiera) dove Vita richiede il tocco. Letto all'avvio." },
        { "setting.game.language.title", "Lingua" },
        { "setting.game.language.help", "Lingua del gioco e dei dialoghi di sistema. US: EN/FR/ES/PT; EU: EN/FR/ES/DE/IT; AS: zh-Hant/zh-Hans/KO. I pacchetti lingua seguono. Letto all'avvio." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. stick sinistro" },
        { "setting.game.left_stick_sensitivity.help", "Risposta dello stick sinistro del controller. Valori più bassi rendono il movimento più dolce. 1 è il predefinito." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. stick destro" },
        { "setting.game.right_stick_sensitivity.help", "Risposta dello stick destro del controller. Valori più bassi rallentano la telecamera. 1 è il predefinito." },

        { "setting.cheats.infinite_health.title", "Salute infinita" },
        { "setting.cheats.infinite_health.help", "Nelle missioni la salute si ricarica al massimo appena scende. Un colpo che la azzera in una volta può ancora abbatterti." },
        { "setting.cheats.infinite_offerings.title", "Offerte illimitate" },
        { "setting.cheats.infinite_offerings.help", "Nelle missioni le offerte non si esauriscono: ogni lancio viene restituito subito, anche quelle già rotte." },
        { "setting.cheats.long_offerings.title", "Offerte prolungate" },
        { "setting.cheats.long_offerings.help", "Le offerte a durata (braccia giganti, armi, armature, potenziamenti) durano fino a fine missione. Vale dal lancio successivo." },
        { "setting.cheats.one_hit_kills.title", "Uccisione in un colpo" },
        { "setting.cheats.one_hit_kills.help", "Nelle missioni i tuoi attacchi sconfiggono i nemici comuni in un colpo. I boss richiedono cinque colpi (limite interno del gioco)." },
        { "setting.cheats.invincible.title", "Invincibile" },
        { "setting.cheats.invincible.help", "Gli attacchi nemici non infliggono danni né ti atterrano, e gli attacchi che costano salute sono gratuiti. Disattivo: i colpi tornano a contare." },
        { "setting.cheats.max_lacrima.title", "Lacrima al massimo" },
        { "setting.cheats.max_lacrima.help", "Mantiene le Lacrima a 9.999.999." },
        { "setting.cheats.max_levels.title", "Livelli al massimo" },
        { "setting.cheats.max_levels.help", "Porta i livelli di Vita e Magia a 99. Non ancora attivo all'inizio della storia mentre il Ritratto nasconde i livelli del Braccio destro." },

        { "setting.multiplayer.network.title", "Rete" },
        { "setting.multiplayer.network.help", "Gioco Ad Hoc (Librom, Rete). local: copie su questo PC. lan: più dispositivi nella stessa rete o VPN (tramite Scheda e Peer)." },
        { "choice.multiplayer.network.local", "Locale" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "Scheda di rete" },
        { "setting.multiplayer.adapter.help", "Scheda di rete usata per Ad Hoc in LAN. Auto sceglie quella che raggiunge il primo peer, altrimenti la connessione predefinita." },
        { "choice.multiplayer.adapter.auto", "Auto" },
        { "setting.multiplayer.peers.title", "Peer (indirizzo host)" },
        { "setting.multiplayer.peers.help", "In LAN su VPN (Tailscale, ZeroTier, Radmin VPN) senza broadcast UDP: indirizzo dell'host o degli altri giocatori, separati da virgole." },
        { "setting.multiplayer.gamepad.title", "Controller" },
        { "setting.multiplayer.gamepad.help", "0: ogni controller guida la finestra attiva. 1-4: solo quel controller, anche in background (due giocatori su un PC)." },

        { "touch.black_rite", "Rito Nero (touch)" },
    };

    // -------------------------------------------------------------------------
    // Portuguese - Brazil (Português) — US (PCSA00152)
    // -------------------------------------------------------------------------
    t["portuguese"] = {
        { "setting.display.full_3d.title", "Resolução 3D nativa" },
        { "setting.display.full_3d.help", "Resolução 3D interna: 0.5x (480x272), 0.75x (720x408, como no Vita) ou 1x (960x544). HUD e menus seguem a escala geral. Reinicie para aplicar." },
        { "setting.display.frame_rate.title", "Taxa de quadros" },
        { "setting.display.frame_rate.help", "60 fps por padrão, 30 como no Vita. Use 40 em telas de 40/80/120 Hz, 45 em 90 Hz (ou VRR). Use 90/120 com tela compatível ou VSync desligado." },

        { "setting.game.dlc.title", "Conteúdos extras (DLC)" },
        { "setting.game.dlc.help", "Desbloqueia os conteúdos adicionais (trajes, capuzes, pactos adicionais e de outro mundo, presentes da PSN e espaços da Página em Branco)." },
        { "setting.game.japan_raiments.title", "Trajes exclusivos do Japão" },
        { "setting.game.japan_raiments.help", "Com DLC ligado, libera os trajes exclusivos do Japão: Sylvan e Benkei. Eles permanecem no save depois de gravado." },
        { "setting.game.spirits_offerings.title", "Oferendas dos Espíritos" },
        { "setting.game.spirits_offerings.help", "Com DLC ligado, libera as 20 oferendas de pré-venda do Soul Sacrifice original via ux0/rePatch/ (requer Mods rePatch). Aplica ao reiniciar." },
        { "setting.game.sortiara_ally.title", "Sortiara como aliada" },
        { "setting.game.sortiara_ally.help", "Adiciona Sortiara aos seus aliados (Retrato > Aliados). Concedida uma vez por save; desligar depois não a remove." },
        { "setting.game.skip_intro.title", "Pular logos de abertura" },
        { "setting.game.skip_intro.help", "Pula o aviso de saúde e os logotipos ao iniciar, indo direto para a tela de título." },
        { "setting.game.pstv_mode.title", "Controles de PS TV" },
        { "setting.game.pstv_mode.help", "Executa como PS TV (sem tela de toque): usa L2/R2 (gatilhos do controle, U/O no teclado) onde o Vita pede toque. Lido ao iniciar." },
        { "setting.game.language.title", "Idioma" },
        { "setting.game.language.help", "Idioma do jogo e diálogos do sistema. US: EN/FR/ES/PT; EU: EN/FR/ES/DE/IT; AS: zh-Hant/zh-Hans/KO. Pacotes de idioma vêm a seguir. Lido ao iniciar." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. analógico esq." },
        { "setting.game.left_stick_sensitivity.help", "Resposta do analógico esquerdo do controle. Valores menores suavizam a movimentação. 1 é o padrão." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. analógico dir." },
        { "setting.game.right_stick_sensitivity.help", "Resposta do analógico direito do controle. Valores menores reduzem a velocidade da câmera. 1 é o padrão." },

        { "setting.cheats.infinite_health.title", "Vida infinita" },
        { "setting.cheats.infinite_health.help", "Em missões, sua vida volta ao máximo assim que cai. Um golpe que zere toda a vida de uma vez ainda pode derrubá-lo." },
        { "setting.cheats.infinite_offerings.title", "Oferendas ilimitadas" },
        { "setting.cheats.infinite_offerings.help", "Em missões, as oferendas não acabam: cada uso é devolvido na hora, inclusive as já quebradas." },
        { "setting.cheats.long_offerings.title", "Oferendas duradouras" },
        { "setting.cheats.long_offerings.help", "Oferendas temporárias (braços gigantes, armas, armaduras, bônus) duram até o fim da missão. Vale a partir do próximo uso." },
        { "setting.cheats.one_hit_kills.title", "Abate em um golpe" },
        { "setting.cheats.one_hit_kills.help", "Em missões, seus ataques derrotam inimigos comuns em um golpe. Chefes levam cinco (limite interno do jogo)." },
        { "setting.cheats.invincible.title", "Invencível" },
        { "setting.cheats.invincible.help", "Ataques inimigos não causam dano nem derrubam, e ataques que custam vida ficam gratuitos. Desligado: golpes voltam a contar." },
        { "setting.cheats.max_lacrima.title", "Lacrima no máximo" },
        { "setting.cheats.max_lacrima.help", "Mantém a Lacrima em 9.999.999." },
        { "setting.cheats.max_levels.title", "Níveis no máximo" },
        { "setting.cheats.max_levels.help", "Eleva os níveis de Vida e Magia para 99. Indisponível bem no início da história enquanto o Retrato oculta os níveis do Braço Direito." },

        { "setting.multiplayer.network.title", "Rede" },
        { "setting.multiplayer.network.help", "Jogo Ad Hoc (Librom, Rede). local: cópias neste PC. lan: dispositivos na mesma rede ou VPN (usando Adaptador e Pares)." },
        { "choice.multiplayer.network.local", "Local" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "Adaptador de rede" },
        { "setting.multiplayer.adapter.help", "Adaptador usado no Ad Hoc em LAN. Auto escolhe o que alcança o primeiro par ou a conexão padrão." },
        { "choice.multiplayer.adapter.auto", "Auto" },
        { "setting.multiplayer.peers.title", "Pares (endereço do host)" },
        { "setting.multiplayer.peers.help", "Em LAN via VPN (Tailscale, ZeroTier, Radmin VPN) sem broadcast UDP: endereço do host ou dos outros jogadores, separados por vírgula." },
        { "setting.multiplayer.gamepad.title", "Controle" },
        { "setting.multiplayer.gamepad.help", "0: qualquer controle comanda a janela ativa. 1-4: apenas esse controle, mesmo em segundo plano (dois jogadores no mesmo PC)." },

        { "touch.black_rite", "Rito Negro (toque)" },
    };

    // -------------------------------------------------------------------------
    // Traditional Chinese (繁體中文) — AS (PCSD00079)
    // -------------------------------------------------------------------------
    t["chinese_t"] = {
        { "setting.display.full_3d.title", "原生 3D 解析度" },
        { "setting.display.full_3d.help", "內部 3D 渲染解析度：0.5x（480x272）、0.75x（720x408，與 Vita 相同）或 1x（960x544）。介面與選單跟隨一般解析度。需重啟生效。" },
        { "setting.display.frame_rate.title", "幀率上限" },
        { "setting.display.frame_rate.help", "預設 60 fps，30 與 Vita 相同。40 適合 40/80/120 Hz，45 適合 90 Hz（或 VRR）；90/120 請搭配相應螢幕或關閉垂直同步。" },

        { "setting.game.dlc.title", "追加內容（DLC）" },
        { "setting.game.dlc.help", "解鎖所有追加內容（服裝、頭飾、追加與異界要請、PSN 贈品及空白頁的鎖定欄位）。" },
        { "setting.game.japan_raiments.title", "日本限定服裝" },
        { "setting.game.japan_raiments.help", "開啟 DLC 時一併解鎖日本限定服裝：Sylvan 與 Benkei。存檔後會永久保留。" },
        { "setting.game.spirits_offerings.title", "初代預購精靈供物" },
        { "setting.game.spirits_offerings.help", "開啟 DLC 時透過 ux0/rePatch/ 解鎖初代《闇魂獻祭》的 20 種預購精靈供物（需開啟模組 rePatch）。下次啟動生效。" },
        { "setting.game.sortiara_ally.title", "索爾提亞拉加入同行者" },
        { "setting.game.sortiara_ally.help", "將索爾提亞拉加入同行者（肖像 > 同行者）。每個存檔僅發放一次，之後關閉此項也不會移除她。" },
        { "setting.game.skip_intro.title", "略過片頭標誌" },
        { "setting.game.skip_intro.help", "啟動時略過健康警語與公司標誌，直接進入標題畫面。" },
        { "setting.game.pstv_mode.title", "PS TV 控制模式" },
        { "setting.game.pstv_mode.help", "以無觸控螢幕的 PS TV 模式執行：原本需要觸控的位置改由 L2／R2（手把板機或鍵盤 U／O）操作。啟動時生效。" },
        { "setting.game.language.title", "語言" },
        { "setting.game.language.help", "遊戲與系統對話框語言。美版：EN/FR/ES/PT；歐版：EN/FR/ES/DE/IT；亞版：繁中／簡中／韓文。已安裝的語言包列於其後。啟動時生效。" },
        { "setting.game.left_stick_sensitivity.title", "左搖桿靈敏度" },
        { "setting.game.left_stick_sensitivity.help", "調整手把左搖桿的反應強度。數值較低會使移動較緩和，預設為 1。" },
        { "setting.game.right_stick_sensitivity.title", "右搖桿靈敏度" },
        { "setting.game.right_stick_sensitivity.help", "調整手把右搖桿的反應強度。數值較低會減慢視角轉動，預設為 1。" },

        { "setting.cheats.infinite_health.title", "無限體力" },
        { "setting.cheats.infinite_health.help", "任務中體力減少後立即補滿。若單次傷害一次扣光全部體力，仍可能倒下。" },
        { "setting.cheats.infinite_offerings.title", "供物無限使用" },
        { "setting.cheats.infinite_offerings.help", "任務中供物次數不會耗盡：每次施放立即恢復，已損毀的供物也會復原。" },
        { "setting.cheats.long_offerings.title", "供物效果延長" },
        { "setting.cheats.long_offerings.help", "具持續時間的供物（巨腕、武器、鎧甲、強化）將持續至任務結束。自下次施放起生效。" },
        { "setting.cheats.one_hit_kills.title", "一擊必殺" },
        { "setting.cheats.one_hit_kills.help", "任務中一擊擊倒普通魔物；頭目需五擊（遊戲限制單次攻擊最多扣除頭目五分之一血量）。" },
        { "setting.cheats.invincible.title", "無敵" },
        { "setting.cheats.invincible.help", "不受敵人傷害也不會硬直擊倒，消耗體力的攻擊也不再扣血。關閉後立即恢復受傷判定。" },
        { "setting.cheats.max_lacrima.title", "淚滴最大值" },
        { "setting.cheats.max_lacrima.help", "將淚滴維持在 9,999,999。" },
        { "setting.cheats.max_levels.title", "等級全滿" },
        { "setting.cheats.max_levels.help", "將聖腕與魔腕等級提升至 99。劇情極早期（肖像尚未顯示右腕等級前）暫不可用。" },

        { "setting.multiplayer.network.title", "網路模式" },
        { "setting.multiplayer.network.help", "Ad Hoc 連線（利布羅姆 > 連線）。local：本機多開連線；lan：同區網或 VPN 跨機連線（搭配網路卡與對等端點）。" },
        { "choice.multiplayer.network.local", "本機" },
        { "choice.multiplayer.network.lan", "區域網路（LAN）" },
        { "setting.multiplayer.adapter.title", "網路卡" },
        { "setting.multiplayer.adapter.help", "LAN 連線使用的網路卡。自動會選取可連通首位對等端點或預設網路的介面。" },
        { "choice.multiplayer.adapter.auto", "自動" },
        { "setting.multiplayer.peers.title", "對等端點（主機位址）" },
        { "setting.multiplayer.peers.help", "透過不傳遞廣播的 VPN（Tailscale、ZeroTier、Radmin VPN）進行 LAN 連線時，填寫主機或其他玩家位址（以逗號分隔）。" },
        { "setting.multiplayer.gamepad.title", "手把編號" },
        { "setting.multiplayer.gamepad.help", "0：所有手把控制目前視窗；1-4：僅由該編號手把控制，即使視窗在背景也有效（單機多開）。" },

        { "touch.black_rite", "禁術（觸控）" },
    };

    // -------------------------------------------------------------------------
    // Simplified Chinese (简体中文) — AS (PCSD00079)
    // -------------------------------------------------------------------------
    t["chinese_s"] = {
        { "setting.display.full_3d.title", "原生 3D 分辨率" },
        { "setting.display.full_3d.help", "内部 3D 渲染分辨率：0.5x（480x272）、0.75x（720x408，与 Vita 相同）或 1x（960x544）。界面与菜单跟随通用分辨率。需重启生效。" },
        { "setting.display.frame_rate.title", "帧率上限" },
        { "setting.display.frame_rate.help", "默认 60 fps，30 与 Vita 相同。40 适合 40/80/120 Hz，45 适合 90 Hz（或 VRR）；90/120 请搭配相应屏幕或关闭垂直同步。" },

        { "setting.game.dlc.title", "追加内容（DLC）" },
        { "setting.game.dlc.help", "解锁全部追加内容（服装、头饰、追加与异界要请、PSN 赠品以及空白页的锁定栏位）。" },
        { "setting.game.japan_raiments.title", "日本限定服装" },
        { "setting.game.japan_raiments.help", "开启 DLC 时一并解锁日本限定服装：Sylvan 与 Benkei。存档后会永久保留。" },
        { "setting.game.spirits_offerings.title", "初代预购精灵供物" },
        { "setting.game.spirits_offerings.help", "开启 DLC 时通过 ux0/rePatch/ 解锁初代《灵魂献祭》的 20 种预购精灵供物（需开启模组 rePatch）。下次启动生效。" },
        { "setting.game.sortiara_ally.title", "索尔提亚拉加入同行者" },
        { "setting.game.sortiara_ally.help", "将索尔提亚拉加入同行者（肖像 > 同行者）。每个存档仅发放一次，之后关闭此项也不会移除她。" },
        { "setting.game.skip_intro.title", "跳过片头标志" },
        { "setting.game.skip_intro.help", "启动时跳过健康提示与公司标志，直接进入标题画面。" },
        { "setting.game.pstv_mode.title", "PS TV 控制模式" },
        { "setting.game.pstv_mode.help", "以无触摸屏的 PS TV 模式运行：原本需要触控的位置改由 L2／R2（手柄扳机或键盘 U／O）操作。启动时生效。" },
        { "setting.game.language.title", "语言" },
        { "setting.game.language.help", "游戏与系统对话框语言。美版：EN/FR/ES/PT；欧版：EN/FR/ES/DE/IT；亚版：繁中／简中／韩文。已安装的语言包列于其后。启动时生效。" },
        { "setting.game.left_stick_sensitivity.title", "左摇杆灵敏度" },
        { "setting.game.left_stick_sensitivity.help", "调整手柄左摇杆的响应强度。数值越低移动越柔和，默认为 1。" },
        { "setting.game.right_stick_sensitivity.title", "右摇杆灵敏度" },
        { "setting.game.right_stick_sensitivity.help", "调整手柄右摇杆的响应强度。数值越低视角转动越慢，默认为 1。" },

        { "setting.cheats.infinite_health.title", "无限体力" },
        { "setting.cheats.infinite_health.help", "任务中体力降低后会立即回满。若单次伤害一次扣光全部体力，仍可能倒下。" },
        { "setting.cheats.infinite_offerings.title", "供物无限使用" },
        { "setting.cheats.infinite_offerings.help", "任务中供物次数不会耗尽：每次施放立即恢复，已损毁的供物也会复原。" },
        { "setting.cheats.long_offerings.title", "供物效果延长" },
        { "setting.cheats.long_offerings.help", "具持续时间的供物（巨腕、武器、铠甲、强化）将持续至任务结束。从下次施放起生效。" },
        { "setting.cheats.one_hit_kills.title", "一击必杀" },
        { "setting.cheats.one_hit_kills.help", "任务中一击击败普通魔物；首领需五击（游戏限制单次攻击最多扣除首领五分之一血量）。" },
        { "setting.cheats.invincible.title", "无敌" },
        { "setting.cheats.invincible.help", "不受敌人伤害也不会硬直击倒，消耗体力的攻击也不再扣血。关闭后立即恢复受伤判定。" },
        { "setting.cheats.max_lacrima.title", "泪滴最大值" },
        { "setting.cheats.max_lacrima.help", "将泪滴保持在 9,999,999。" },
        { "setting.cheats.max_levels.title", "等级全满" },
        { "setting.cheats.max_levels.help", "将圣腕与魔腕等级提升至 99。剧情极早期（肖像尚未显示右腕等级前）暂不可用。" },

        { "setting.multiplayer.network.title", "网络模式" },
        { "setting.multiplayer.network.help", "Ad Hoc 联机（利布罗姆 > 联机）。local：本机多开联机；lan：同局域网或 VPN 跨机联机（配合网卡与对等地址）。" },
        { "choice.multiplayer.network.local", "本地" },
        { "choice.multiplayer.network.lan", "局域网（LAN）" },
        { "setting.multiplayer.adapter.title", "网络适配器" },
        { "setting.multiplayer.adapter.help", "LAN 联机使用的网卡。自动会选择可连通首个对等节点或默认网络的网卡。" },
        { "choice.multiplayer.adapter.auto", "自动" },
        { "setting.multiplayer.peers.title", "对等节点（主机地址）" },
        { "setting.multiplayer.peers.help", "在不转发广播的 VPN（Tailscale、ZeroTier、Radmin VPN）下进行 LAN 联机时，填写主机或其他玩家地址（逗号分隔）。" },
        { "setting.multiplayer.gamepad.title", "手柄编号" },
        { "setting.multiplayer.gamepad.help", "0：所有手柄控制当前窗口；1-4：仅由该编号手柄控制，窗口在后台也有效（单机多开）。" },

        { "touch.black_rite", "禁术（触控）" },
    };

    // -------------------------------------------------------------------------
    // Korean (한국어) — AS (PCSD00079)
    // -------------------------------------------------------------------------
    t["korean"] = {
        { "setting.display.full_3d.title", "네이티브 3D 해상도" },
        { "setting.display.full_3d.help", "내부 3D 해상도: 0.5x(480x272), 0.75x(720x408, Vita 기본) 또는 1x(960x544). HUD와 메뉴는 일반 해상도 배율을 따릅니다. 재시작 후 적용." },
        { "setting.display.frame_rate.title", "프레임 레이트" },
        { "setting.display.frame_rate.help", "기본 60fps, Vita와 동일한 30fps. 40은 40/80/120Hz, 45는 90Hz(또는 VRR)용이며 90/120은 해당 주사율 화면이나 VSync 끔에서 사용하세요." },

        { "setting.game.dlc.title", "추가 콘텐츠 (DLC)" },
        { "setting.game.dlc.help", "추가 콘텐츠(의상, 후드, 추가 및 이계 요청, PSN 선물, 백지 페이지 잠금 슬롯)를 잠금 해제합니다." },
        { "setting.game.japan_raiments.title", "일본 한정 의상" },
        { "setting.game.japan_raiments.help", "DLC가 켜져 있을 때 일본 한정 의상(Sylvan, Benkei)도 함께 지급합니다. 저장 후 세이브에 유지됩니다." },
        { "setting.game.spirits_offerings.title", "오리지널 정령 공물" },
        { "setting.game.spirits_offerings.help", "DLC가 켜져 있을 때 ux0/rePatch/를 통해 초대 소울 새크리파이스의 예약 특전 공물 20종을 지급합니다(모드 rePatch 필요). 재시작 후 적용." },
        { "setting.game.sortiara_ally.title", "소르티아라 동료 추가" },
        { "setting.game.sortiara_ally.help", "소르티아라를 동료(초상 > 동료)에 추가합니다. 세이브당 한 번 지급되며, 나중에 꺼도 사라지지 않습니다." },
        { "setting.game.skip_intro.title", "인트로 로고 건너뛰기" },
        { "setting.game.skip_intro.help", "시작 시 건강 주의사항과 회사 로고를 건너뛰고 바로 타이틀 화면을 엽니다." },
        { "setting.game.pstv_mode.title", "PS TV 조작 모드" },
        { "setting.game.pstv_mode.help", "터치스크린이 없는 PS TV로 실행합니다. 터치가 필요한 구간을 L2/R2(게임패드 트리거, 키보드 U/O)로 조작할 수 있습니다. 시작 시 적용." },
        { "setting.game.language.title", "언어" },
        { "setting.game.language.help", "게임 및 시스템 대화상자 언어입니다. US: EN/FR/ES/PT, EU: EN/FR/ES/DE/IT, AS: 번체/간체/한국어. 설치된 언어 팩은 그 뒤에 표시됩니다. 시작 시 적용." },
        { "setting.game.left_stick_sensitivity.title", "왼쪽 스틱 감도" },
        { "setting.game.left_stick_sensitivity.help", "게임패드 왼쪽 스틱의 반응 강도입니다. 낮을수록 이동이 부드러워지며 기본값은 1입니다." },
        { "setting.game.right_stick_sensitivity.title", "오른쪽 스틱 감도" },
        { "setting.game.right_stick_sensitivity.help", "게임패드 오른쪽 스틱의 반응 강도입니다. 낮을수록 카메라 회전이 느려지며 기본값은 1입니다." },

        { "setting.cheats.infinite_health.title", "체력 무한" },
        { "setting.cheats.infinite_health.help", "퀘스트 중 체력이 줄어들면 즉시 최대치로 채워집니다. 한 번에 전체 체력을 잃는 공격에는 쓰러질 수 있습니다." },
        { "setting.cheats.infinite_offerings.title", "공물 무제한" },
        { "setting.cheats.infinite_offerings.help", "퀘스트 중 공물 사용 횟수가 줄어들지 않습니다. 사용 즉시 회복되며 이미 소모된 공물도 복구됩니다." },
        { "setting.cheats.long_offerings.title", "공물 지속 시간 연장" },
        { "setting.cheats.long_offerings.help", "지속 효과가 있는 공물(거대 팔, 무기, 갑옷, 버프)이 퀘스트가 끝날 때까지 유지됩니다. 다음 시전부터 적용됩니다." },
        { "setting.cheats.one_hit_kills.title", "일격 처치" },
        { "setting.cheats.one_hit_kills.help", "퀘스트에서 일반 적을 한 번에 쓰러뜨립니다. 보스는 5회 타격이 필요합니다(게임 내부 1회 최대 피해 제한)." },
        { "setting.cheats.invincible.title", "무적" },
        { "setting.cheats.invincible.help", "적의 공격에 피해를 입거나 넘어지지 않으며 체력을 소모하는 공격도 무료가 됩니다. 끄면 즉시 피격 판정이 돌아옵니다." },
        { "setting.cheats.max_lacrima.title", "라크리마 최대" },
        { "setting.cheats.max_lacrima.help", "라크리마를 9,999,999로 유지합니다." },
        { "setting.cheats.max_levels.title", "레벨 최대" },
        { "setting.cheats.max_levels.help", "성/마 레벨을 99로 올립니다. 스토리 극초반(초상에 오른팔 레벨이 표시되기 전)에는 아직 적용되지 않습니다." },

        { "setting.multiplayer.network.title", "네트워크" },
        { "setting.multiplayer.network.help", "Ad Hoc 플레이(리브롬 > 네트워크). local: 이 PC의 여러 창끼리, lan: 같은 네트워크나 VPN의 기기끼리(어댑터 및 피어 사용)." },
        { "choice.multiplayer.network.local", "로컬" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "네트워크 어댑터" },
        { "setting.multiplayer.adapter.help", "LAN Ad Hoc에 사용할 네트워크 어댑터입니다. 자동은 첫 번째 피어나 기본 인터넷 경로의 어댑터를 선택합니다." },
        { "choice.multiplayer.adapter.auto", "자동" },
        { "setting.multiplayer.peers.title", "피어 (호스트 주소)" },
        { "setting.multiplayer.peers.help", "브로드캐스트가 통과하지 않는 VPN(Tailscale, ZeroTier, Radmin VPN) 환경에서 호스트 또는 다른 플레이어 주소를 쉼표로 구분해 입력합니다." },
        { "setting.multiplayer.gamepad.title", "게임패드" },
        { "setting.multiplayer.gamepad.help", "0: 모든 게임패드가 활성 창을 조작. 1-4: 해당 번호 게임패드만 사용하며 백그라운드에서도 작동(한 PC에서 멀티플레이)." },

        { "touch.black_rite", "금술 (터치)" },
    };

    return t;
}

} // namespace

const game_frontend::MenuTranslations &menu_translations() {
    static const game_frontend::MenuTranslations translations = build_translations();
    return translations;
}

} // namespace ss_delta
