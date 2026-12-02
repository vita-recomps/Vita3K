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
        { "setting.display.full_3d.help", "720x408 est la résolution 3D d'origine sur Vita. L'interface suit la résolution générale. Redémarrez pour appliquer." },
        { "setting.display.frame_rate.title", "Fréquence d'images" },
        { "setting.display.frame_rate.help", "60 ips par défaut, 30 comme sur Vita. 40 pour écrans 40/80/120 Hz, 45 pour 90 Hz (ou VRR). 90/120 avec écran adapté ou VSync désactivée." },

        { "setting.game.dlc.title", "Contenus téléchargeables (DLC)" },
        { "setting.game.dlc.help", "Débloque les contenus additionnels (tenues, capuches, pactes additionnels et d'un autre monde, cadeaux PSN et emplacements de Page vierge)." },
        { "setting.game.japan_raiments.title", "Tenues exclusives au Japon" },
        { "setting.game.japan_raiments.help", "Avec DLC activé, ajoute les tenues exclusives au Japon : Sylvan et Benkei. Elles restent dans la sauvegarde une fois enregistrée." },
        { "setting.game.spirits_offerings.title", "Offrandes des Esprits (original)" },
        { "setting.game.spirits_offerings.help", "Avec DLC activé, ajoute les 20 offrandes de précommande du Soul Sacrifice original via ux0/rePatch/ (Mods rePatch requis). Actif au prochain démarrage." },
        { "setting.game.sortiara_ally.title", "Sortiara comme alliée" },
        { "setting.game.sortiara_ally.help", "Ajoute Sortiara à vos alliés (Portrait > Choix des alliés) une fois par sauvegarde. Désactiver l’option par la suite ne la retire pas." },
        { "setting.game.skip_intro.title", "Passer les logos d'intro" },
        { "setting.game.skip_intro.help", "Ignore l’avertissement de santé et les logos au démarrage pour accéder directement à l’écran titre." },
        { "setting.game.pstv_mode.title", "Commandes PS TV" },
        { "setting.game.pstv_mode.help", "Exécute le jeu comme sur PS TV (sans écran tactile) : utilise L2/R2 (gâchettes manette, U/O au clavier) à la place des zones tactiles. Lu au démarrage." },
        { "setting.game.language.title", "Langue du jeu" },
        { "setting.game.language.help", "Langue du jeu et des dialogues système. US : EN/FR/ES/PT ; EU : EN/FR/ES/DE/IT ; AS : zh-Hant/zh-Hans/KO. Les packs de langue installés suivent. Lu au démarrage." },
        { "setting.game.left_stick_sensitivity.title", "Sensibilité du stick gauche" },
        { "setting.game.left_stick_sensitivity.help", "Réactivité du stick gauche de la manette. Une valeur plus basse réduit la réponse aux mouvements du stick. Valeur par défaut : 1." },
        { "setting.game.right_stick_sensitivity.title", "Sensibilité du stick droit" },
        { "setting.game.right_stick_sensitivity.help", "Réactivité du stick droit de la manette. Une valeur plus basse ralentit la rotation de la caméra. 1 est la valeur par défaut." },

        { "setting.cheats.infinite_health.title", "Santé infinie" },
        { "setting.cheats.infinite_health.help", "En quête, votre santé revient au maximum dès qu’elle baisse. Un coup qui vous fait perdre toute votre santé peut encore vous mettre à terre." },
        { "setting.cheats.infinite_offerings.title", "Offrandes illimitées" },
        { "setting.cheats.infinite_offerings.help", "En quête, chaque utilisation est aussitôt restituée. Les offrandes déjà brisées sont également restaurées." },
        { "setting.cheats.long_offerings.title", "Offrandes durables" },
        { "setting.cheats.long_offerings.help", "Les offrandes à effet prolongé (bras géants, armes, armures, bonus) durent jusqu'à la fin de la quête. Prend effet au prochain lancer." },
        { "setting.cheats.one_hit_kills.title", "Élimination en un coup" },
        { "setting.cheats.one_hit_kills.help", "En quête, vos attaques vainquent les ennemis ordinaires en un coup. Les boss en demandent cinq (plafond interne du jeu)." },
        { "setting.cheats.invincible.title", "Invincible" },
        { "setting.cheats.invincible.help", "Les attaques ennemies ne causent ni dégâts, ni déséquilibre, ni chute. Vos attaques ne consomment plus de santé. Désactiver l’option rétablit aussitôt les effets des coups." },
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
        { "setting.multiplayer.peers.help", "Sur un VPN sans diffusion UDP (Tailscale, ZeroTier, Radmin VPN), saisissez les adresses de l’hôte ou des autres joueurs, séparées par des virgules." },
        { "setting.multiplayer.gamepad.title", "Manette" },
        { "setting.multiplayer.gamepad.help", "0 : toutes les manettes contrôlent la fenêtre active. 1-4 : uniquement cette manette, même fenêtre en arrière-plan (multijoueur sur un PC)." },

        { "touch.black_rite", "Rite Obscur (tactile)" },
    };

    // -------------------------------------------------------------------------
    // Spanish (Español) — US (PCSA00152) & EU (PCSF00532)
    // -------------------------------------------------------------------------
    t["spanish"] = {
        { "setting.display.full_3d.title", "Resolución 3D nativa" },
        { "setting.display.full_3d.help", "720x408 es la resolución 3D original de Vita. La interfaz y los menús siguen la escala general. Reinicia para aplicar." },
        { "setting.display.frame_rate.title", "Tasa de fotogramas" },
        { "setting.display.frame_rate.help", "60 fps por defecto, 30 como en Vita. Usa 40 en pantallas de 40/80/120 Hz, 45 en 90 Hz (o VRR). Usa 90/120 con pantalla acorde o sin VSync." },

        { "setting.game.dlc.title", "Contenido descargable (DLC)" },
        { "setting.game.dlc.help", "Desbloquea los contenidos adicionales (atuendos, capuchas, pactos adicionales y de otro mundo, regalos de PSN y ranuras de Página en blanco)." },
        { "setting.game.japan_raiments.title", "Atuendos exclusivos de Japón" },
        { "setting.game.japan_raiments.help", "Con DLC activado, añade los atuendos exclusivos de Japón: Sylvan y Benkei. Permanecen en la partida una vez guardada." },
        { "setting.game.spirits_offerings.title", "Ofrendas de los Espíritus" },
        { "setting.game.spirits_offerings.help", "Con DLC activado, añade las 20 ofrendas de reserva del Soul Sacrifice original mediante ux0/rePatch/ (requiere Mods rePatch). Al reiniciar." },
        { "setting.game.sortiara_ally.title", "Sortiara como aliada" },
        { "setting.game.sortiara_ally.help", "Añade a Sortiara a tus aliados (Retrato > Elegir aliados) una vez por partida guardada. Desactivar la opción más adelante no la elimina." },
        { "setting.game.skip_intro.title", "Omitir logos iniciales" },
        { "setting.game.skip_intro.help", "Omite el aviso de salud y los logotipos al arrancar para abrir directamente en la pantalla de título." },
        { "setting.game.pstv_mode.title", "Controles PS TV" },
        { "setting.game.pstv_mode.help", "Ejecuta el juego como en PS TV (sin táctil): usa L2/R2 (gatillos del mando, U/O en teclado) donde Vita pide tocar la pantalla. Se lee al iniciar." },
        { "setting.game.language.title", "Idioma del juego" },
        { "setting.game.language.help", "Idioma del juego y de los diálogos del sistema. US: EN/FR/ES/PT. EU: EN/FR/ES/DE/IT. AS: zh-Hant/zh-Hans/KO. Los paquetes instalados aparecen al final. Se aplica al iniciar." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. stick izquierdo" },
        { "setting.game.left_stick_sensitivity.help", "Sensibilidad del stick izquierdo del mando. Con un valor más bajo, el movimiento responde menos al stick. El valor predeterminado es 1." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. stick derecho" },
        { "setting.game.right_stick_sensitivity.help", "Respuesta del stick derecho del mando. Valores más bajos frenan el giro de cámara. 1 es el valor predeterminado." },

        { "setting.cheats.infinite_health.title", "Salud infinita" },
        { "setting.cheats.infinite_health.help", "En misiones, tu salud se rellena al máximo en cuanto baja. Un golpe que la agote de una vez aún puede derribarte." },
        { "setting.cheats.infinite_offerings.title", "Ofrendas ilimitadas" },
        { "setting.cheats.infinite_offerings.help", "En las misiones, recuperas al instante cada uso de una ofrenda. También se restauran las ofrendas ya rotas." },
        { "setting.cheats.long_offerings.title", "Ofrendas duraderas" },
        { "setting.cheats.long_offerings.help", "Las ofrendas de efecto temporal (brazos gigantes, armas, armaduras, mejoras) duran hasta el fin de la misión. Cuenta desde el próximo uso." },
        { "setting.cheats.one_hit_kills.title", "Derrotar de un golpe" },
        { "setting.cheats.one_hit_kills.help", "En misiones, tus ataques vencen a enemigos comunes de un golpe. Los jefes requieren cinco (límite interno del juego)." },
        { "setting.cheats.invincible.title", "Invencible" },
        { "setting.cheats.invincible.help", "Los ataques enemigos no te dañan, no te hacen tambalear ni te derriban. Tus ataques dejan de consumir salud. Al desactivarlo, los golpes vuelven a contar al instante." },
        { "setting.cheats.max_lacrima.title", "Lacrima al máximo" },
        { "setting.cheats.max_lacrima.help", "Mantiene tu Lacrima en 9.999.999." },
        { "setting.cheats.max_levels.title", "Niveles al máximo" },
        { "setting.cheats.max_levels.help", "Sube los niveles de vida y magia a 99. Se aplica cuando Retrato ya muestra los niveles del brazo derecho." },

        { "setting.multiplayer.network.title", "Red" },
        { "setting.multiplayer.network.help", "Juego Ad Hoc (Librom, Red). local: copias en este PC. lan: equipos en la misma red o VPN (mediante Adaptador y Pares)." },
        { "choice.multiplayer.network.local", "Local" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "Adaptador de red" },
        { "setting.multiplayer.adapter.help", "Adaptador usado para el juego Ad Hoc en LAN. Auto elige el que alcanza al primer par o la conexión principal." },
        { "choice.multiplayer.adapter.auto", "Auto" },
        { "setting.multiplayer.peers.title", "Pares (dirección del host)" },
        { "setting.multiplayer.peers.help", "En una VPN sin difusión UDP (Tailscale, ZeroTier, Radmin VPN), introduce las direcciones del anfitrión o de otros jugadores, separadas por comas." },
        { "setting.multiplayer.gamepad.title", "Mando" },
        { "setting.multiplayer.gamepad.help", "0: todos los mandos controlan la ventana activa. 1-4: solo ese mando, incluso en segundo plano (dos jugadores en un PC)." },

        { "touch.black_rite", "Rito Negro (táctil)" },
    };

    // -------------------------------------------------------------------------
    // German (Deutsch) — EU (PCSF00532)
    // -------------------------------------------------------------------------
    t["german"] = {
        { "setting.display.full_3d.title", "Native 3D-Auflösung" },
        { "setting.display.full_3d.help", "720x408 ist die ursprüngliche 3D-Auflösung der Vita. HUD und Menüs folgen der allgemeinen Auflösung. Neustart nötig." },
        { "setting.display.frame_rate.title", "Bildrate" },
        { "setting.display.frame_rate.help", "Standard 60 fps, 30 wie auf der Vita. 40 für 40/80/120 Hz, 45 für 90 Hz (oder VRR). 90/120 mit passendem Bildschirm oder ohne VSync." },

        { "setting.game.dlc.title", "Erweiterungen (DLC)" },
        { "setting.game.dlc.help", "Schaltet Zusatzinhalte frei: Gewänder, Kapuzen, Zusatz- und Anderswelt-Pakte, PSN-Geschenke und gesperrte Plätze der leeren Seite." },
        { "setting.game.japan_raiments.title", "Japan-exklusive Gewänder" },
        { "setting.game.japan_raiments.help", "Mit aktiviertem DLC werden auch die japanischen Gewänder Sylvan und Benkei freigeschaltet. Sie bleiben im Spielstand erhalten." },
        { "setting.game.spirits_offerings.title", "Geister-Opfergaben (Original)" },
        { "setting.game.spirits_offerings.help", "Mit DLC werden auch die 20 Vorbesteller-Opfergaben aus dem ersten Soul Sacrifice über ux0/rePatch/ aktiviert (Mods rePatch nötig). Ab Neustart." },
        { "setting.game.sortiara_ally.title", "Sortiara als Verbündete" },
        { "setting.game.sortiara_ally.help", "Fügt Sortiara einmal pro Spielstand hinzu (Porträt > Verbündete wählen). Sie bleibt auch erhalten, wenn du die Option später deaktivierst." },
        { "setting.game.skip_intro.title", "Intro-Logos überspringen" },
        { "setting.game.skip_intro.help", "Überspringt Gesundheitswarnung und Firmenlogos beim Start und öffnet direkt den Titelbildschirm." },
        { "setting.game.pstv_mode.title", "PS-TV-Steuerung" },
        { "setting.game.pstv_mode.help", "Läuft als PS TV ohne Touchscreen: nutzt L2/R2 (Trigger am Gamepad, U/O auf Tastatur) statt Touch-Eingaben. Gilt beim Spielstart." },
        { "setting.game.language.title", "Spielsprache" },
        { "setting.game.language.help", "Spiel- und Systemdialogsprache. US: EN/FR/ES/PT; EU: EN/FR/ES/DE/IT; AS: zh-Hant/zh-Hans/KO. Installierte Sprachpakete folgen danach. Gilt beim Start." },
        { "setting.game.left_stick_sensitivity.title", "Empfindlichkeit linker Stick" },
        { "setting.game.left_stick_sensitivity.help", "Ansprechverhalten des linken Gamepad-Sticks. Niedrigere Werte dämpfen Bewegungen. 1 ist der Standard." },
        { "setting.game.right_stick_sensitivity.title", "Empfindlichkeit rechter Stick" },
        { "setting.game.right_stick_sensitivity.help", "Ansprechverhalten des rechten Gamepad-Sticks. Niedrigere Werte verlangsamen die Kameradrehung. 1 ist der Standard." },

        { "setting.cheats.infinite_health.title", "Unendliche Gesundheit" },
        { "setting.cheats.infinite_health.help", "In Quests wird deine Gesundheit sofort wieder voll aufgefüllt. Ein Treffer, der sie komplett auf einmal abzieht, kann dich noch besiegen." },
        { "setting.cheats.infinite_offerings.title", "Unbegrenzte Opfergaben" },
        { "setting.cheats.infinite_offerings.help", "In Quests wird jede Nutzung einer Opfergabe sofort wiederhergestellt. Auch bereits zerbrochene Opfergaben werden repariert." },
        { "setting.cheats.long_offerings.title", "Dauerhafte Opfergaben" },
        { "setting.cheats.long_offerings.help", "Zeitlich begrenzte Opfergaben (Riesenarme, Waffen, Rüstungen, Buffs) halten bis zum Quest-Ende. Gilt ab dem nächsten Einsatz." },
        { "setting.cheats.one_hit_kills.title", "Besiegen mit einem Treffer" },
        { "setting.cheats.one_hit_kills.help", "In Quests besiegen deine Angriffe normale Gegner mit einem Treffer. Bosse benötigen fünf (internes Schadenslimit des Spiels)." },
        { "setting.cheats.invincible.title", "Unverwundbar" },
        { "setting.cheats.invincible.help", "Gegnerische Angriffe verursachen keinen Schaden und bringen dich weder ins Taumeln noch zu Fall. Eigene Angriffe kosten keine Gesundheit. Beim Ausschalten wirken Treffer sofort wieder." },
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

        { "touch.black_rite", "Schwarzes Ritual (Touch)" },
    };

    // -------------------------------------------------------------------------
    // Italian (Italiano) — EU (PCSF00532)
    // -------------------------------------------------------------------------
    t["italian"] = {
        { "setting.display.full_3d.title", "Risoluzione 3D nativa" },
        { "setting.display.full_3d.help", "720x408 è la risoluzione 3D originale su Vita. HUD e menu seguono la scala generale. Riavvia per applicare." },
        { "setting.display.frame_rate.title", "Frame rate" },
        { "setting.display.frame_rate.help", "60 fps predefiniti, 30 come su Vita. 40 per schermi 40/80/120 Hz, 45 per 90 Hz (o VRR). 90/120 con schermo adatto o VSync disattivo." },

        { "setting.game.dlc.title", "Contenuti aggiuntivi (DLC)" },
        { "setting.game.dlc.help", "Sblocca i contenuti aggiuntivi (vesti, cappucci, patti aggiuntivi e ultraterreni, doni PSN e gli slot della Pagina bianca)." },
        { "setting.game.japan_raiments.title", "Vesti esclusive del Giappone" },
        { "setting.game.japan_raiments.help", "Con i DLC attivi, sblocca anche le vesti esclusive del Giappone: Sylvan e Benkei. Una volta salvata la partita, le vesti restano disponibili." },
        { "setting.game.spirits_offerings.title", "Offerte degli Spiriti (orig.)" },
        { "setting.game.spirits_offerings.help", "Con i DLC attivi, aggiunge le 20 offerte del bonus di prenotazione del primo Soul Sacrifice. Richiede Mod (rePatch). Si applica al riavvio." },
        { "setting.game.sortiara_ally.title", "Sortiara come alleata" },
        { "setting.game.sortiara_ally.help", "Aggiunge Sortiara una volta per salvataggio (Ritratto > Seleziona alleati). Disattivare l’opzione in seguito non la rimuove." },
        { "setting.game.skip_intro.title", "Salta loghi iniziali" },
        { "setting.game.skip_intro.help", "Salta l'avviso sulla salute e i loghi all'avvio aprendo direttamente la schermata del titolo." },
        { "setting.game.pstv_mode.title", "Comandi PS TV" },
        { "setting.game.pstv_mode.help", "Esegue il gioco come su PS TV (senza touch): usa L2/R2 (grilletti del controller, U/O su tastiera) dove Vita richiede il tocco. Letto all'avvio." },
        { "setting.game.language.title", "Lingua del gioco" },
        { "setting.game.language.help", "Lingua del gioco e dei dialoghi di sistema. US: EN/FR/ES/PT. EU: EN/FR/ES/DE/IT. AS: zh-Hant/zh-Hans/KO. I pacchetti installati compaiono in fondo. Si applica all’avvio." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. stick sinistro" },
        { "setting.game.left_stick_sensitivity.help", "Sensibilità dello stick sinistro del controller. Con un valore più basso, il movimento risponde meno allo stick. Il valore predefinito è 1." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. stick destro" },
        { "setting.game.right_stick_sensitivity.help", "Risposta dello stick destro del controller. Valori più bassi rallentano la telecamera. 1 è il predefinito." },

        { "setting.cheats.infinite_health.title", "Salute infinita" },
        { "setting.cheats.infinite_health.help", "Nelle missioni la salute si ricarica al massimo appena scende. Un colpo che la azzera in una volta può ancora abbatterti." },
        { "setting.cheats.infinite_offerings.title", "Offerte illimitate" },
        { "setting.cheats.infinite_offerings.help", "In missione, ogni uso di un’offerta viene recuperato subito. Vengono ripristinate anche le offerte già distrutte." },
        { "setting.cheats.long_offerings.title", "Offerte prolungate" },
        { "setting.cheats.long_offerings.help", "Le offerte a durata (braccia giganti, armi, armature, potenziamenti) durano fino a fine missione. Vale dal lancio successivo." },
        { "setting.cheats.one_hit_kills.title", "Uccisione in un colpo" },
        { "setting.cheats.one_hit_kills.help", "Nelle missioni i tuoi attacchi sconfiggono i nemici comuni in un colpo. I boss richiedono cinque colpi (limite interno del gioco)." },
        { "setting.cheats.invincible.title", "Invincibile" },
        { "setting.cheats.invincible.help", "Gli attacchi nemici non ti danneggiano, non ti fanno barcollare e non ti atterrano. I tuoi attacchi non consumano salute. Disattivando l’opzione, i colpi tornano subito ad avere effetto." },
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
        { "setting.multiplayer.gamepad.help", "0: tutti i controller controllano la finestra attiva. 1-4: solo il controller indicato, anche quando la finestra è in secondo piano." },

        { "touch.black_rite", "Rituale oscuro (touch)" },
    };

    // -------------------------------------------------------------------------
    // Portuguese - Brazil (Português) — US (PCSA00152)
    // -------------------------------------------------------------------------
    t["portuguese"] = {
        { "setting.display.full_3d.title", "Resolução 3D nativa" },
        { "setting.display.full_3d.help", "720x408 é a resolução 3D original do Vita. HUD e menus seguem a escala geral. Reinicie para aplicar." },
        { "setting.display.frame_rate.title", "Taxa de quadros" },
        { "setting.display.frame_rate.help", "60 fps por padrão, 30 como no Vita. Use 40 em telas de 40/80/120 Hz, 45 em 90 Hz (ou VRR). Use 90/120 com tela compatível ou VSync desligado." },

        { "setting.game.dlc.title", "Conteúdo adicional (DLC)" },
        { "setting.game.dlc.help", "Desbloqueia os conteúdos adicionais (trajes, capuzes, pactos adicionais e de outro mundo, presentes da PSN e espaços da Página em Branco)." },
        { "setting.game.japan_raiments.title", "Trajes exclusivos do Japão" },
        { "setting.game.japan_raiments.help", "Com os DLCs ativados, libera também os trajes exclusivos do Japão: Sylvan e Benkei. Depois de salvar a partida, os trajes continuam disponíveis." },
        { "setting.game.spirits_offerings.title", "Oferendas dos Espíritos" },
        { "setting.game.spirits_offerings.help", "Com DLC ligado, libera as 20 oferendas de pré-venda do Soul Sacrifice original via ux0/rePatch/ (requer Mods rePatch). Aplica ao reiniciar." },
        { "setting.game.sortiara_ally.title", "Sortiara como aliada" },
        { "setting.game.sortiara_ally.help", "Adiciona Sortiara aos aliados (Retrato > Selecionar aliados) uma vez por partida salva. Desativar a opção depois não a remove." },
        { "setting.game.skip_intro.title", "Pular logos de abertura" },
        { "setting.game.skip_intro.help", "Pula o aviso de saúde e os logotipos ao iniciar, indo direto para a tela de título." },
        { "setting.game.pstv_mode.title", "Controles de PS TV" },
        { "setting.game.pstv_mode.help", "Executa como PS TV (sem tela de toque): usa L2/R2 (gatilhos do controle, U/O no teclado) onde o Vita pede toque. Lido ao iniciar." },
        { "setting.game.language.title", "Idioma do jogo" },
        { "setting.game.language.help", "Idioma do jogo e diálogos do sistema. US: EN/FR/ES/PT; EU: EN/FR/ES/DE/IT; AS: zh-Hant/zh-Hans/KO. Pacotes de idioma vêm a seguir. Lido ao iniciar." },
        { "setting.game.left_stick_sensitivity.title", "Sensib. analógico esq." },
        { "setting.game.left_stick_sensitivity.help", "Sensibilidade do analógico esquerdo. Com valores menores, o movimento responde menos ao analógico. O padrão é 1." },
        { "setting.game.right_stick_sensitivity.title", "Sensib. analógico dir." },
        { "setting.game.right_stick_sensitivity.help", "Resposta do analógico direito do controle. Valores menores reduzem a velocidade da câmera. 1 é o padrão." },

        { "setting.cheats.infinite_health.title", "Vida infinita" },
        { "setting.cheats.infinite_health.help", "Em missões, sua vida volta ao máximo assim que cai. Um golpe que zere toda a vida de uma vez ainda pode derrubá-lo." },
        { "setting.cheats.infinite_offerings.title", "Oferendas ilimitadas" },
        { "setting.cheats.infinite_offerings.help", "Em missões, cada uso de uma oferenda é recuperado na hora. Oferendas já quebradas também são restauradas." },
        { "setting.cheats.long_offerings.title", "Oferendas duradouras" },
        { "setting.cheats.long_offerings.help", "Oferendas temporárias (braços gigantes, armas, armaduras, bônus) duram até o fim da missão. Vale a partir do próximo uso." },
        { "setting.cheats.one_hit_kills.title", "Abate em um golpe" },
        { "setting.cheats.one_hit_kills.help", "Em missões, seus ataques derrotam inimigos comuns em um golpe. Chefes levam cinco (limite interno do jogo)." },
        { "setting.cheats.invincible.title", "Invencível" },
        { "setting.cheats.invincible.help", "Ataques inimigos não causam dano, não fazem você cambalear e não derrubam. Seus ataques deixam de consumir vida. Ao desativar, os golpes voltam a fazer efeito na hora." },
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
        { "setting.multiplayer.peers.help", "Em VPNs sem broadcast UDP (Tailscale, ZeroTier, Radmin VPN), informe os endereços do host ou dos outros jogadores, separados por vírgula." },
        { "setting.multiplayer.gamepad.title", "Controle" },
        { "setting.multiplayer.gamepad.help", "0: qualquer controle comanda a janela ativa. 1-4: apenas esse controle, mesmo em segundo plano (dois jogadores no mesmo PC)." },

        { "touch.black_rite", "Ritual obscuro (toque)" },
    };

    // -------------------------------------------------------------------------
    // Traditional Chinese (繁體中文) — AS (PCSD00079)
    // -------------------------------------------------------------------------
    t["chinese_t"] = {
        { "setting.display.full_3d.title", "原生 3D 解析度" },
        { "setting.display.full_3d.help", "720x408 是 Vita 原本的 3D 解析度。HUD 與選單沿用一般解析度倍率。重啟後生效。" },
        { "setting.display.frame_rate.title", "影格率" },
        { "setting.display.frame_rate.help", "預設 60 fps，Vita 為 30 fps。40 適用於 40/80/120 Hz，45 適用於 90 Hz，兩者皆可搭配 VRR。90/120 請使用相符的更新率或關閉垂直同步。" },

        { "setting.game.dlc.title", "追加內容（DLC）" },
        { "setting.game.dlc.help", "解鎖追加內容，包括服裝、頭巾、追加與異界委託、PSN 贈品，以及白紙頁面原本鎖定的 5 個欄位。" },
        { "setting.game.japan_raiments.title", "日本限定服裝" },
        { "setting.game.japan_raiments.help", "啟用 DLC 時一併解鎖日本限定服裝 Sylvan 與弁慶之法衣。存檔後會保留。" },
        { "setting.game.spirits_offerings.title", "初代預購特典：精靈供物" },
        { "setting.game.spirits_offerings.help", "啟用 DLC 及模組（rePatch）後，下次啟動時會透過 ux0/rePatch/ 為每個存檔發放一次初代《闇魂獻祭》的 20 種預購特典供物。關閉後會從遊戲中移除。" },
        { "setting.game.sortiara_ally.title", "讓妮穆艾成為同行者" },
        { "setting.game.sortiara_ally.help", "將妮穆艾加入同行者（吾之肖像 > 選擇同行者）。每個存檔只會加入一次，之後關閉此設定也會保留。" },
        { "setting.game.skip_intro.title", "略過片頭標誌" },
        { "setting.game.skip_intro.help", "啟動時略過健康警語與公司標誌，直接進入標題畫面。" },
        { "setting.game.pstv_mode.title", "PS TV 控制模式" },
        { "setting.game.pstv_mode.help", "以無觸控螢幕的 PS TV 模式執行：原本需要觸控的位置改由 L2／R2（手把板機或鍵盤 U／O）操作。啟動時生效。" },
        { "setting.game.language.title", "遊戲語言" },
        { "setting.game.language.help", "遊戲與系統對話框語言。美版及歐版不支援所選語言時使用英文，亞洲版使用繁體中文。已安裝的語言套件列在內建語言後。重啟後生效。" },
        { "setting.game.left_stick_sensitivity.title", "左搖桿靈敏度" },
        { "setting.game.left_stick_sensitivity.help", "調整手把左搖桿的靈敏度。數值越低，同樣的搖桿位移造成的移動越小。預設為 1。" },
        { "setting.game.right_stick_sensitivity.title", "右搖桿靈敏度" },
        { "setting.game.right_stick_sensitivity.help", "調整手把右搖桿的反應強度。數值較低會減慢視角轉動，預設為 1。" },

        { "setting.cheats.infinite_health.title", "無限體力" },
        { "setting.cheats.infinite_health.help", "任務中體力一減少就會立即補滿，但單次攻擊若耗盡體力，仍可能倒下。" },
        { "setting.cheats.infinite_offerings.title", "供物無限使用" },
        { "setting.cheats.infinite_offerings.help", "任務中每次施放後會立即補回使用次數，已損壞的供物也會復原。" },
        { "setting.cheats.long_offerings.title", "供物效果延長" },
        { "setting.cheats.long_offerings.help", "有持續時間的供物（如右臂巨大化、武器、鎧甲及強化）會維持到任務結束。從下次施放起生效。" },
        { "setting.cheats.one_hit_kills.title", "一擊必殺" },
        { "setting.cheats.one_hit_kills.help", "任務中一擊擊倒普通魔物；頭目需五擊（遊戲限制單次攻擊最多扣除頭目五分之一血量）。" },
        { "setting.cheats.invincible.title", "無敵" },
        { "setting.cheats.invincible.help", "敵人的攻擊不會造成傷害、硬直或擊倒。原本會消耗體力的攻擊也不再扣除體力。關閉後立即恢復正常。" },
        { "setting.cheats.max_lacrima.title", "利布洛姆之淚最大值" },
        { "setting.cheats.max_lacrima.help", "將利布洛姆之淚維持在 9,999,999。" },
        { "setting.cheats.max_levels.title", "等級升至上限" },
        { "setting.cheats.max_levels.help", "將生命與魔力等級提升至 99。「吾之肖像」顯示右臂等級後才會生效。" },

        { "setting.multiplayer.network.title", "網路模式" },
        { "setting.multiplayer.network.help", "Ad Hoc 遊玩（利布洛姆 > 通訊）。本機：同一台裝置上的多個遊戲視窗。區域網路：透過同一區網或 VPN 與其他裝置連線。" },
        { "choice.multiplayer.network.local", "本機" },
        { "choice.multiplayer.network.lan", "區域網路（LAN）" },
        { "setting.multiplayer.adapter.title", "網路卡" },
        { "setting.multiplayer.adapter.help", "區域網路連線使用的網路卡。自動會選擇能連到第一個對等端的網路卡，若未指定對等端則使用預設路由。" },
        { "choice.multiplayer.adapter.auto", "自動" },
        { "setting.multiplayer.peers.title", "對等端（主機位址）" },
        { "setting.multiplayer.peers.help", "透過不轉送 UDP 廣播的 VPN（如 Tailscale）連線時，輸入主機或其他玩家的位址，以逗號分隔。" },
        { "setting.multiplayer.gamepad.title", "手把編號" },
        { "setting.multiplayer.gamepad.help", "0：所有手把都能操作使用中的視窗。1–4：只有指定編號的手把能操作，即使視窗在背景也有效。" },

        { "touch.black_rite", "禁術（觸控）" },
    };

    // -------------------------------------------------------------------------
    // Simplified Chinese (简体中文) — AS (PCSD00079)
    // -------------------------------------------------------------------------
    t["chinese_s"] = {
        { "setting.display.full_3d.title", "原生 3D 分辨率" },
        { "setting.display.full_3d.help", "720x408 是 Vita 原本的 3D 分辨率。HUD 和菜单沿用常规分辨率倍率。重启后生效。" },
        { "setting.display.frame_rate.title", "帧率" },
        { "setting.display.frame_rate.help", "默认 60 fps，Vita 为 30 fps。40 适用于 40/80/120 Hz，45 适用于 90 Hz，两者均可搭配 VRR。90/120 请使用匹配的刷新率或关闭垂直同步。" },

        { "setting.game.dlc.title", "追加内容（DLC）" },
        { "setting.game.dlc.help", "解锁追加内容，包括服装、兜帽、追加和异界委托、PSN 赠品，以及白纸页面原先锁定的 5 个栏位。" },
        { "setting.game.japan_raiments.title", "日本限定服装" },
        { "setting.game.japan_raiments.help", "启用 DLC 时一并解锁日本限定服装 Sylvan 和弁庆之法衣。保存后会保留在存档中。" },
        { "setting.game.spirits_offerings.title", "初代预购奖励：精灵供物" },
        { "setting.game.spirits_offerings.help", "启用 DLC 和模组（rePatch）后，下次启动时会通过 ux0/rePatch/ 为每个存档发放一次初代的 20 种预购奖励供物。关闭后会从游戏中移除。" },
        { "setting.game.sortiara_ally.title", "让妮穆艾成为同行者" },
        { "setting.game.sortiara_ally.help", "将妮穆艾加入同行者（吾之肖像 > 选择同行者）。每个存档只会加入一次，之后关闭此选项也会保留。" },
        { "setting.game.skip_intro.title", "跳过片头标志" },
        { "setting.game.skip_intro.help", "启动时跳过健康提示与公司标志，直接进入标题画面。" },
        { "setting.game.pstv_mode.title", "PS TV 控制模式" },
        { "setting.game.pstv_mode.help", "以无触摸屏的 PS TV 模式运行：原本需要触控的位置改由 L2／R2（手柄扳机或键盘 U／O）操作。启动时生效。" },
        { "setting.game.language.title", "游戏语言" },
        { "setting.game.language.help", "游戏和系统对话框语言。美版和欧版不支持所选语言时使用英语，亚洲版使用繁体中文。已安装的语言包列在内置语言之后。重启后生效。" },
        { "setting.game.left_stick_sensitivity.title", "左摇杆灵敏度" },
        { "setting.game.left_stick_sensitivity.help", "调整手柄左摇杆的灵敏度。数值越低，相同的摇杆幅度带来的移动越小。默认为 1。" },
        { "setting.game.right_stick_sensitivity.title", "右摇杆灵敏度" },
        { "setting.game.right_stick_sensitivity.help", "调整手柄右摇杆的响应强度。数值越低视角转动越慢，默认为 1。" },

        { "setting.cheats.infinite_health.title", "无限体力" },
        { "setting.cheats.infinite_health.help", "任务中体力一减少就会立即回满，但单次攻击若耗尽体力，仍可能倒下。" },
        { "setting.cheats.infinite_offerings.title", "供物无限使用" },
        { "setting.cheats.infinite_offerings.help", "任务中每次施放后会立即补回使用次数，已损坏的供物也会复原。" },
        { "setting.cheats.long_offerings.title", "供物效果延长" },
        { "setting.cheats.long_offerings.help", "有持续时间的供物（如右臂巨大化、武器、铠甲和强化）会持续到任务结束。从下次施放起生效。" },
        { "setting.cheats.one_hit_kills.title", "一击必杀" },
        { "setting.cheats.one_hit_kills.help", "任务中一击击败普通魔物；首领需五击（游戏限制单次攻击最多扣除首领五分之一血量）。" },
        { "setting.cheats.invincible.title", "无敌" },
        { "setting.cheats.invincible.help", "敌人的攻击不会造成伤害、硬直或击倒。原本消耗体力的攻击也不再扣除体力。关闭后立即恢复正常。" },
        { "setting.cheats.max_lacrima.title", "利布洛姆之泪最大值" },
        { "setting.cheats.max_lacrima.help", "将利布洛姆之泪保持在 9,999,999。" },
        { "setting.cheats.max_levels.title", "等级升至上限" },
        { "setting.cheats.max_levels.help", "将生命和魔力等级提升到 99。“吾之肖像”显示右臂等级后才会生效。" },

        { "setting.multiplayer.network.title", "网络模式" },
        { "setting.multiplayer.network.help", "Ad Hoc 联机（利布洛姆 > 通讯）。本机：同一设备上的多个游戏窗口。局域网：通过同一局域网或 VPN 与其他设备联机。" },
        { "choice.multiplayer.network.local", "本机" },
        { "choice.multiplayer.network.lan", "局域网（LAN）" },
        { "setting.multiplayer.adapter.title", "网络适配器" },
        { "setting.multiplayer.adapter.help", "局域网联机使用的网卡。自动会选择能连接首个对等节点的网卡；未指定节点时使用默认路由。" },
        { "choice.multiplayer.adapter.auto", "自动" },
        { "setting.multiplayer.peers.title", "对等节点（主机地址）" },
        { "setting.multiplayer.peers.help", "通过不转发 UDP 广播的 VPN（如 Tailscale）联机时，输入主机或其他玩家的地址，用逗号分隔。" },
        { "setting.multiplayer.gamepad.title", "手柄编号" },
        { "setting.multiplayer.gamepad.help", "0：所有手柄均可操作当前窗口。1–4：仅指定编号的手柄可操作，窗口在后台时也有效。" },

        { "touch.black_rite", "禁术（触控）" },
    };

    // -------------------------------------------------------------------------
    // Korean (한국어) — AS (PCSD00079)
    // -------------------------------------------------------------------------
    t["korean"] = {
        { "setting.display.full_3d.title", "네이티브 3D 해상도" },
        { "setting.display.full_3d.help", "720x408은 Vita의 기본 3D 해상도입니다. HUD와 메뉴는 일반 해상도 배율을 따릅니다. 재시작 후 적용됩니다." },
        { "setting.display.frame_rate.title", "프레임률" },
        { "setting.display.frame_rate.help", "기본값은 60fps이며 Vita는 30fps입니다. 40fps는 40/80/120Hz, 45fps는 90Hz에 적합하며 둘 다 VRR에서 쓸 수 있습니다. 90/120fps는 주사율을 맞추거나 수직 동기화를 끄세요." },

        { "setting.game.dlc.title", "추가 콘텐츠(DLC)" },
        { "setting.game.dlc.help", "의상, 후드, 추가 및 이계 요청, PSN 선물과 백지 페이지의 잠겨 있는 슬롯 5개를 해제합니다." },
        { "setting.game.japan_raiments.title", "일본 한정 의상" },
        { "setting.game.japan_raiments.help", "DLC를 켜면 일본 한정 의상인 Sylvan과 벤케이의 법의도 지급합니다. 게임을 저장하면 의상이 유지됩니다." },
        { "setting.game.spirits_offerings.title", "전작 정령 공물" },
        { "setting.game.spirits_offerings.help", "DLC와 모드(rePatch)를 켜면 다음 실행 시 ux0/rePatch/를 통해 전작의 예약 특전 공물 20종을 저장 데이터마다 한 번 지급합니다. 이 설정을 끄면 게임에서 공물이 제거됩니다." },
        { "setting.game.sortiara_ally.title", "니뮤에를 동행자로 추가" },
        { "setting.game.sortiara_ally.help", "니뮤에를 동행자로 추가합니다(나의 초상 > 동행자 선택). 저장 데이터마다 한 번만 추가되며 이후 설정을 꺼도 유지됩니다." },
        { "setting.game.skip_intro.title", "인트로 로고 건너뛰기" },
        { "setting.game.skip_intro.help", "시작할 때 건강 경고와 회사 로고를 건너뛰고 바로 타이틀 화면으로 이동합니다." },
        { "setting.game.pstv_mode.title", "PS TV 조작 모드" },
        { "setting.game.pstv_mode.help", "터치스크린이 없는 PS TV의 조작 방식을 사용합니다. 터치가 필요한 곳에서 L2/R2(게임패드 트리거 또는 키보드 U/O)를 사용합니다. 재시작 후 적용됩니다." },
        { "setting.game.language.title", "게임 언어" },
        { "setting.game.language.help", "게임과 시스템 대화 상자의 언어입니다. 미지원 언어 선택 시 북미·유럽판은 영어, 아시아판은 중국어(번체)를 사용합니다. 설치한 언어 팩은 목록 끝에 표시됩니다. 재시작 후 적용됩니다." },
        { "setting.game.left_stick_sensitivity.title", "왼쪽 스틱 감도" },
        { "setting.game.left_stick_sensitivity.help", "게임패드 왼쪽 스틱의 감도입니다. 값이 낮을수록 같은 스틱 입력으로 이동하는 양이 줄어듭니다. 기본값은 1입니다." },
        { "setting.game.right_stick_sensitivity.title", "오른쪽 스틱 감도" },
        { "setting.game.right_stick_sensitivity.help", "게임패드 오른쪽 스틱의 반응 강도입니다. 낮을수록 카메라 회전이 느려지며 기본값은 1입니다." },

        { "setting.cheats.infinite_health.title", "무한 체력" },
        { "setting.cheats.infinite_health.help", "퀘스트 중 체력이 줄어들면 즉시 최대치로 회복됩니다. 한 번에 체력을 모두 잃으면 쓰러질 수 있습니다." },
        { "setting.cheats.infinite_offerings.title", "공물 무제한" },
        { "setting.cheats.infinite_offerings.help", "퀘스트 중 공물을 사용하면 사용 횟수가 즉시 복구됩니다. 이미 파손된 공물도 복구됩니다." },
        { "setting.cheats.long_offerings.title", "공물 지속 시간 연장" },
        { "setting.cheats.long_offerings.help", "오른팔 거대화, 무기, 갑옷, 강화처럼 지속 시간이 있는 공물의 효과가 퀘스트가 끝날 때까지 유지됩니다. 다음 시전부터 적용됩니다." },
        { "setting.cheats.one_hit_kills.title", "일격 처치" },
        { "setting.cheats.one_hit_kills.help", "퀘스트 중 일반 적을 한 번에 쓰러뜨립니다. 보스는 한 번에 최대 체력의 1/5만 잃으므로 5번 맞혀야 합니다." },
        { "setting.cheats.invincible.title", "무적" },
        { "setting.cheats.invincible.help", "적의 공격으로 피해를 입거나 경직되거나 쓰러지지 않습니다. 체력을 소모하던 공격도 체력 소모 없이 사용합니다. 끄면 즉시 원래대로 돌아갑니다." },
        { "setting.cheats.max_lacrima.title", "리브롬의 눈물 최대치" },
        { "setting.cheats.max_lacrima.help", "리브롬의 눈물을 9,999,999로 유지합니다." },
        { "setting.cheats.max_levels.title", "레벨 최대치" },
        { "setting.cheats.max_levels.help", "생명과 마력 레벨을 99로 올립니다. '나의 초상'에 오른팔 레벨이 표시된 뒤에 적용됩니다." },

        { "setting.multiplayer.network.title", "네트워크 모드" },
        { "setting.multiplayer.network.help", "애드혹 플레이(리브롬 > 교신하기). 로컬: 한 기기의 여러 게임 창끼리 연결합니다. LAN: 같은 네트워크나 VPN의 다른 기기와 연결합니다." },
        { "choice.multiplayer.network.local", "로컬" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "네트워크 어댑터" },
        { "setting.multiplayer.adapter.help", "LAN에 사용할 네트워크 어댑터입니다. 자동은 첫 번째 피어에 연결할 수 있는 어댑터를 선택합니다. 피어를 지정하지 않으면 기본 경로를 사용합니다." },
        { "choice.multiplayer.adapter.auto", "자동" },
        { "setting.multiplayer.peers.title", "피어(호스트 주소)" },
        { "setting.multiplayer.peers.help", "브로드캐스트가 통과하지 않는 VPN(Tailscale, ZeroTier, Radmin VPN) 환경에서 호스트 또는 다른 플레이어 주소를 쉼표로 구분해 입력합니다." },
        { "setting.multiplayer.gamepad.title", "게임패드 번호" },
        { "setting.multiplayer.gamepad.help", "0: 모든 게임패드가 활성 창을 조작합니다. 1–4: 지정한 번호의 게임패드만 사용하며 창이 백그라운드에 있어도 작동합니다." },

        { "touch.black_rite", "금술(터치)" },
    };

    t["russian"] = {
        { "setting.display.full_3d.title", "Внутреннее разрешение 3D" },
        { "setting.display.full_3d.help", "На Vita игра использует 720×408. Интерфейс масштабируется отдельно по настройке разрешения экрана. Действует после перезапуска." },
        { "setting.display.frame_rate.title", "Частота кадров" },
        { "setting.display.frame_rate.help", "По умолчанию 60 кадров/с, на Vita — 30. Для экранов 40/80/120 Гц подходит 40 кадров/с, для 90 Гц — 45. Режимы 90/120 требуют подходящего экрана или отключения вертикальной синхронизации." },
        { "setting.game.dlc.title", "Дополнения (DLC)" },
        { "setting.game.dlc.help", "Открывает дополнительные костюмы, капюшоны, пакты, в том числе из других миров, подарки PSN и ячейки чистых страниц." },
        { "setting.game.japan_raiments.title", "Японские костюмы" },
        { "setting.game.japan_raiments.help", "При включённых DLC добавляет японские костюмы Сильвана и Бэнкэя. После сохранения они останутся у персонажа." },
        { "setting.game.spirits_offerings.title", "Дары духов из оригинальной игры" },
        { "setting.game.spirits_offerings.help", "При включённых DLC добавляет 20 даров за предзаказ первой Soul Sacrifice через ux0/rePatch/. Включите «Моды (rePatch)» и перезапустите игру." },
        { "setting.game.sortiara_ally.title", "Сортиара в союзниках" },
        { "setting.game.sortiara_ally.help", "Добавляет Сортиару в список союзников в разделе портрета. Добавляется один раз на сохранение и останется в списке после отключения опции." },
        { "setting.game.skip_intro.title", "Пропустить заставки" },
        { "setting.game.skip_intro.help", "Пропускать предупреждение и логотипы при запуске и сразу переходить к титульному экрану." },
        { "setting.game.pstv_mode.title", "Управление PS TV" },
        { "setting.game.pstv_mode.help", "Использовать схему PS TV без сенсорного экрана. Для сенсорных действий нажимайте L2/R2 (курки геймпада или U/O на клавиатуре). Действует после перезапуска." },
        { "setting.game.language.title", "Язык игры" },
        { "setting.game.language.help", "Язык игры и системных диалогов зависит от региона. Установленные языковые пакеты доступны в конце списка. Действует после перезапуска. Язык меню настроек выбирается отдельно." },
        { "setting.game.left_stick_sensitivity.title", "Чувствительность левого стика" },
        { "setting.game.left_stick_sensitivity.help", "Уменьшите значение для более плавной реакции на отклонение левого стика. По умолчанию 1." },
        { "setting.game.right_stick_sensitivity.title", "Чувствительность правого стика" },
        { "setting.game.right_stick_sensitivity.help", "Уменьшите значение для более медленного поворота камеры правым стиком. По умолчанию 1." },
        { "setting.cheats.infinite_health.title", "Бесконечное здоровье" },
        { "setting.cheats.infinite_health.help", "Во время задания здоровье восстанавливается сразу после получения урона. Удар, снимающий всё здоровье сразу, всё ещё может сбить с ног." },
        { "setting.cheats.infinite_offerings.title", "Неограниченные дары" },
        { "setting.cheats.infinite_offerings.help", "После использования дара число применений сразу восстанавливается. Сломанные дары также восстанавливаются." },
        { "setting.cheats.long_offerings.title", "Продлить действие даров" },
        { "setting.cheats.long_offerings.help", "Эффекты даров (гигантская рука, оружие, броня, усиления) сохраняются до конца задания. Действует со следующего применения." },
        { "setting.cheats.one_hit_kills.title", "Убийство с одного удара" },
        { "setting.cheats.one_hit_kills.help", "Обычные враги погибают от одного удара. Для босса требуется пять ударов из-за ограничения урона в игре." },
        { "setting.cheats.invincible.title", "Неуязвимость" },
        { "setting.cheats.invincible.help", "Атаки врагов не наносят урон и не сбивают с ног. Ваши атаки не расходуют здоровье. Отключение сразу возвращает обычное действие ударов." },
        { "setting.cheats.max_lacrima.title", "Максимум слёз Либрома" },
        { "setting.cheats.max_lacrima.help", "Поддерживает запас слёз Либрома на уровне 9 999 999." },
        { "setting.cheats.max_levels.title", "Максимальные уровни" },
        { "setting.cheats.max_levels.help", "Повышает уровни жизни и магии до 99. Доступно после того, как в портрете появятся уровни правой руки." },
        { "setting.multiplayer.network.title", "Сеть" },
        { "setting.multiplayer.network.help", "Сетевая игра Ad Hoc через Либрома. Локальный режим соединяет окна на одном компьютере. Режим LAN соединяет устройства в общей сети или VPN." },
        { "choice.multiplayer.network.local", "На одном компьютере" },
        { "choice.multiplayer.network.lan", "По сети (LAN)" },
        { "setting.multiplayer.adapter.title", "Сетевой адаптер" },
        { "setting.multiplayer.adapter.help", "Адаптер для игры по сети. Автоматически выбирается интерфейс, через который доступен первый узел, или основное подключение." },
        { "choice.multiplayer.adapter.auto", "Авто" },
        { "setting.multiplayer.peers.title", "Адреса игроков" },
        { "setting.multiplayer.peers.help", "Если VPN не передаёт широковещательные пакеты (Tailscale, ZeroTier, Radmin VPN), введите IP-адреса хоста или других игроков через запятую." },
        { "setting.multiplayer.gamepad.title", "Геймпад" },
        { "setting.multiplayer.gamepad.help", "0 — активным окном управляет любой геймпад. 1–4 — только геймпад с указанным номером, в том числе когда окно в фоне." },
        { "touch.black_rite", "Тёмный обряд (касание)" },
    };

    t["japanese"] = {
        { "setting.display.full_3d.title", "3D描画解像度" },
        { "setting.display.full_3d.help", "Vitaの標準は720×408です。HUDとメニューには「解像度倍率」が適用されます。変更は再起動後に反映されます。" },
        { "setting.display.frame_rate.title", "フレームレート" },
        { "setting.display.frame_rate.help", "標準は60fps、Vitaは30fpsです。40/80/120Hzの画面には40fps、90Hzには45fpsが適しています。VRRではどちらも使えます。60Hz固定で垂直同期を使うと40/45fpsでは動きにむらが出ます。90/120fpsでは対応画面を使うか、垂直同期をオフにしてください。" },
        { "setting.game.dlc.title", "追加コンテンツ（DLC）" },
        { "setting.game.dlc.help", "衣装、フード、追加要請や異界の要請、PSNの贈り物を解放します。「白紙のページ」の保存枠も5つ増えます。" },
        { "setting.game.japan_raiments.title", "日本限定の衣装" },
        { "setting.game.japan_raiments.help", "DLCが有効なとき、日本限定の衣装2種（弁慶の法衣など）を追加します。一度セーブすると衣装は手元に残ります。" },
        { "setting.game.spirits_offerings.title", "前作の予約特典供物" },
        { "setting.game.spirits_offerings.help", "DLCが有効なとき、前作『ソウル・サクリファイス』の予約特典の供物20種を追加します。「MOD（rePatch）」をオンにして再起動してください。" },
        { "setting.game.sortiara_ally.title", "ニミュエを同行者に追加" },
        { "setting.game.sortiara_ally.help", "「我が肖像」でニミュエを同行者として選べるようになります。追加はセーブデータごとに一度だけです。セーブ後にオフにしても同行者に残ります。" },
        { "setting.game.skip_intro.title", "起動時のロゴをスキップ" },
        { "setting.game.skip_intro.help", "起動時の注意表示と会社ロゴをスキップし、タイトル画面を開きます。" },
        { "setting.game.pstv_mode.title", "PS TVの操作" },
        { "setting.game.pstv_mode.help", "PS Vita TVと同様に、タッチ操作をL2／R2（パッドのトリガー、キーボードのU／O）で行えます。再起動後に反映されます。" },
        { "setting.game.language.title", "ゲームの言語" },
        { "setting.game.language.help", "ゲーム本編とシステムダイアログの言語を選びます。選べる言語はゲームの地域版によって異なります。追加した言語パックは一覧の末尾に表示されます。変更は再起動後に反映されます。設定画面の言語は「メニューの言語」で変更できます。" },
        { "setting.game.left_stick_sensitivity.title", "左スティックの感度" },
        { "setting.game.left_stick_sensitivity.help", "値を下げると、左スティックを傾けたときの移動の反応が緩やかになります。標準は1です。" },
        { "setting.game.right_stick_sensitivity.title", "右スティックの感度" },
        { "setting.game.right_stick_sensitivity.help", "値を下げると、右スティックでカメラを回す速度が遅くなります。標準は1です。" },
        { "setting.cheats.infinite_health.title", "体力自動全回復" },
        { "setting.cheats.infinite_health.help", "クエスト中に体力が減ると、すぐに全回復します。一撃で体力が尽きた場合は倒れることがあります。" },
        { "setting.cheats.infinite_offerings.title", "供物の使用回数を無制限にする" },
        { "setting.cheats.infinite_offerings.help", "魔法を使うたびに供物の使用回数が元に戻ります。すでに壊れた供物も復活します。" },
        { "setting.cheats.long_offerings.title", "供物の効果を持続" },
        { "setting.cheats.long_offerings.help", "剛腕や武器、鎧、能力強化などの効果がクエスト終了まで続きます。次に使う魔法から有効です。" },
        { "setting.cheats.one_hit_kills.title", "一撃で撃破" },
        { "setting.cheats.one_hit_kills.help", "通常の魔物を一撃で倒せます。ボスへのダメージは一撃につき体力の5分の1までのため、撃破には5回攻撃する必要があります。" },
        { "setting.cheats.invincible.title", "無敵" },
        { "setting.cheats.invincible.help", "敵の攻撃を受けてもダメージやのけぞりが発生せず、自分の攻撃でも体力を消費しません。オフにするとすぐに元に戻ります。" },
        { "setting.cheats.max_lacrima.title", "リブロムの涙を最大にする" },
        { "setting.cheats.max_lacrima.help", "リブロムの涙を9,999,999に保ちます。" },
        { "setting.cheats.max_levels.title", "生命・魔力レベルを最大にする" },
        { "setting.cheats.max_levels.help", "生命レベルと魔力レベルをともに99にします。「我が肖像」に右腕のレベルが表示されるようになると使えます。" },
        { "setting.multiplayer.network.title", "通信方式" },
        { "setting.multiplayer.network.help", "リブロムからアドホック通信を始めます。「同じPC内」は1台のPCで開いたゲーム同士を、「LAN」は同じネットワークやVPN上の端末同士を接続します。" },
        { "choice.multiplayer.network.local", "同じPC内" },
        { "choice.multiplayer.network.lan", "LAN" },
        { "setting.multiplayer.adapter.title", "ネットワークアダプター" },
        { "setting.multiplayer.adapter.help", "LANで使うアダプターを選びます。「自動」は最初の接続先に到達できるものを使います。接続先が未指定なら既定の経路を使います。" },
        { "choice.multiplayer.adapter.auto", "自動" },
        { "setting.multiplayer.peers.title", "接続先アドレス" },
        { "setting.multiplayer.peers.help", "ブロードキャストが届かないVPN（Tailscale、ZeroTier、Radmin VPNなど）では、ホストやほかのプレイヤーのIPアドレスを半角コンマで区切って入力してください。" },
        { "setting.multiplayer.gamepad.title", "ゲームパッド番号" },
        { "setting.multiplayer.gamepad.help", "0ではすべてのパッドが手前のウィンドウを操作します。1～4では指定番号のパッドだけが、このウィンドウを背面にあるときも操作できます。" },
        { "touch.black_rite", "禁術（タッチ）" },
    };

    return t;
}

} // namespace

const game_frontend::MenuTranslations &menu_translations() {
    static const game_frontend::MenuTranslations translations = build_translations();
    return translations;
}

} // namespace ss_delta
