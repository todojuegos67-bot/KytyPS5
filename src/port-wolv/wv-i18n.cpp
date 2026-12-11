// Marvel's Wolverine PC port: the menus' strings (wv-i18n.h). Columns: es (the key, as in the code), en, pt, fr, it, de.
#include "port-wolv/wv-i18n.h"

#include <cstring>
#include <string>
#include <unordered_map>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace Port::I18n {

const char* const kMenuLanguages[]     = {"es", "en", "pt", "fr", "it", "de"};
const char* const kMenuLanguageNames[] = {"Español", "English", "Português", "Français", "Italiano", "Deutsch"};
const int         kMenuLanguageCount   = 6;

namespace {

int g_lang = 0;

struct Row {
	const char* text[6]; // es (the key, as written in the code), en, pt, fr, it, de
};

// clang-format off
const Row kRows[] = {
	{{"Teclado", "Keyboard", "Teclado", "Clavier", "Tastiera", "Tastatur"}},
	{{"Teclado y ratón", "Keyboard and mouse", "Teclado e rato", "Clavier et souris", "Tastiera e mouse", "Tastatur und Maus"}},
	{{"Jugar con teclado y ratón (WASD y ratón para la cámara). El último que toques, mando o teclado, manda.", "Play with keyboard and mouse (WASD, mouse for the camera). Whatever you touched last, controller or keyboard, is used.", "Jogar com teclado e rato (WASD e rato para a câmara). O último que tocares, comando ou teclado, manda.", "Jouer au clavier et à la souris (ZQSD/WASD, souris pour la caméra). Le dernier touché, manette ou clavier, est utilisé.", "Gioca con tastiera e mouse (WASD, mouse per la telecamera). Conta l'ultimo toccato, controller o tastiera.", "Mit Tastatur und Maus spielen (WASD, Maus für die Kamera). Was zuletzt benutzt wurde, Controller oder Tastatur, zählt."}},
	{{"Sensibilidad del ratón", "Mouse sensitivity", "Sensibilidade do rato", "Sensibilité de la souris", "Sensibilità del mouse", "Mausempfindlichkeit"}},
	{{"Velocidad de la cámara con el ratón. Sin aceleración.", "Camera speed with the mouse. No acceleration.", "Velocidade da câmara com o rato. Sem aceleração.", "Vitesse de la caméra à la souris. Sans accélération.", "Velocità della telecamera con il mouse. Senza accelerazione.", "Kamerageschwindigkeit mit der Maus. Ohne Beschleunigung."}},
	{{"Invertir ratón vertical", "Invert mouse vertical", "Inverter rato vertical", "Inverser la souris verticale", "Inverti mouse verticale", "Maus vertikal invertieren"}},
	{{"Mover el ratón hacia arriba mira hacia abajo.", "Moving the mouse up looks down.", "Mover o rato para cima olha para baixo.", "Monter la souris fait regarder vers le bas.", "Muovere il mouse in su guarda in giù.", "Maus nach oben schaut nach unten."}},
	{{"Intro / clic: pulsa la tecla o botón del ratón nuevo. Esc: cancelar.", "Enter / click: press the new key or mouse button. Esc: cancel.", "Enter / clique: carrega na nova tecla ou botão do rato. Esc: cancelar.", "Entrée / clic : appuyez sur la nouvelle touche ou le bouton de souris. Échap : annuler.", "Invio / clic: premi il nuovo tasto o pulsante del mouse. Esc: annulla.", "Enter / Klick: neue Taste oder Maustaste drücken. Esc: abbrechen."}},
	{{"Pulsa una tecla...", "Press a key...", "Carrega numa tecla...", "Appuyez sur une touche...", "Premi un tasto...", "Taste drücken..."}},
	{{"Restablecer teclas", "Reset keys", "Repor teclas", "Réinitialiser les touches", "Ripristina tasti", "Tasten zurücksetzen"}},
	{{"Vuelve a las teclas por defecto.", "Back to the default keys.", "Volta às teclas predefinidas.", "Revient aux touches par défaut.", "Torna ai tasti predefiniti.", "Zurück zu den Standardtasten."}},
	{{"Avanzar", "Move forward", "Avançar", "Avancer", "Avanti", "Vorwärts"}},
	{{"Retroceder", "Move back", "Recuar", "Reculer", "Indietro", "Rückwärts"}},
	{{"Izquierda", "Left", "Esquerda", "Gauche", "Sinistra", "Links"}},
	{{"Derecha", "Right", "Direita", "Droite", "Destra", "Rechts"}},
	{{"Cruz (A)", "Cross (A)", "Cruz (A)", "Croix (A)", "Croce (A)", "Kreuz (A)"}},
	{{"Círculo (B)", "Circle (B)", "Círculo (B)", "Rond (B)", "Cerchio (B)", "Kreis (B)"}},
	{{"Cuadrado (X)", "Square (X)", "Quadrado (X)", "Carré (X)", "Quadrato (X)", "Quadrat (X)"}},
	{{"Triángulo (Y)", "Triangle (Y)", "Triângulo (Y)", "Triangle (Y)", "Triangolo (Y)", "Dreieck (Y)"}},
	{{"L3 (pulsar stick izq.)", "L3 (press left stick)", "L3 (premir analógico esq.)", "L3 (clic stick gauche)", "L3 (premi levetta sin.)", "L3 (linken Stick drücken)"}},
	{{"R3 (pulsar stick der.)", "R3 (press right stick)", "R3 (premir analógico dir.)", "R3 (clic stick droit)", "R3 (premi levetta des.)", "R3 (rechten Stick drücken)"}},
	{{"Cruceta arriba", "D-pad up", "Direcional cima", "Croix haut", "Croce su", "Steuerkreuz oben"}},
	{{"Cruceta derecha", "D-pad right", "Direcional direita", "Croix droite", "Croce destra", "Steuerkreuz rechts"}},
	{{"Cruceta abajo", "D-pad down", "Direcional baixo", "Croix bas", "Croce giù", "Steuerkreuz unten"}},
	{{"Cruceta izquierda", "D-pad left", "Direcional esquerda", "Croix gauche", "Croce sinistra", "Steuerkreuz links"}},
	{{"Options (Menú)", "Options (Menu)", "Options (Menu)", "Options (Menu)", "Options (Menu)", "Options (Menü)"}},
	{{"Panel táctil (Vista)", "Touch pad (View)", "Painel tátil (Ver)", "Pavé tactile (Affichage)", "Touchpad (Visualizza)", "Touchpad (Ansicht)"}},
	{{"Ratón izq.", "Left mouse", "Rato esq.", "Souris gauche", "Mouse sin.", "Linke Maustaste"}},
	{{"Ratón der.", "Right mouse", "Rato dir.", "Souris droite", "Mouse des.", "Rechte Maustaste"}},
	{{"Rueda (clic)", "Wheel (click)", "Roda (clique)", "Molette (clic)", "Rotella (clic)", "Mausrad (Klick)"}},
	{{"Rueda arriba", "Wheel up", "Roda para cima", "Molette haut", "Rotella su", "Mausrad hoch"}},
	{{"Rueda abajo", "Wheel down", "Roda para baixo", "Molette bas", "Rotella giù", "Mausrad runter"}},
	{{"Ratón 4", "Mouse 4", "Rato 4", "Souris 4", "Mouse 4", "Maus 4"}},
	{{"Ratón 5", "Mouse 5", "Rato 5", "Souris 5", "Mouse 5", "Maus 5"}},
	{{"Resolución", "Resolution", "Resolução", "Résolution", "Risoluzione", "Auflösung"}},
	{{"La resolución del juego: la del 3D y la de salida. Con un reescalador, el 3D se dibuja por debajo y se sube a esta.", "The game's resolution: the 3D and the output. With an upscaler, the 3D is drawn below it and scaled up to it.", "A resolução do jogo: a do 3D e a de saída. Com um upscaler, o 3D é desenhado abaixo e ampliado para ela.", "La résolution du jeu : celle de la 3D et de la sortie. Avec un upscaler, la 3D est rendue en dessous puis agrandie.", "La risoluzione del gioco: quella del 3D e dell'uscita. Con un upscaler, il 3D viene disegnato sotto e scalato a questa.", "Die Auflösung des Spiels: 3D und Ausgabe. Mit einem Upscaler wird das 3D darunter gerendert und hochskaliert."}},
	{{"Resolución a la que dibuja el juego bajo la elegida. Rendimiento: más FPS, menos nitidez.", "How far below the chosen resolution the game draws. Performance: more FPS, less sharpness.", "Quanto abaixo da resolução escolhida o jogo desenha. Desempenho: mais FPS, menos nitidez.", "À quelle résolution le jeu dessine sous celle choisie. Performance : plus de FPS, moins de netteté.", "Quanto sotto la risoluzione scelta disegna il gioco. Prestazioni: più FPS, meno nitidezza.", "Wie weit unter der gewählten Auflösung das Spiel rendert. Leistung: mehr FPS, weniger Schärfe."}},
	{{"Pone las filas de calidad y la resolución de una vez. No toca el reescalador, FPS ni frame generation.", "Sets the quality rows and the resolution at once. It does not touch the upscaler, FPS or frame generation.", "Define as linhas de qualidade e a resolução de uma vez. Não mexe no upscaler, FPS nem frame generation.", "Règle les lignes de qualité et la résolution d'un coup. Ne touche pas l'upscaler, les FPS ni la frame generation.", "Imposta le righe di qualità e la risoluzione in una volta. Non tocca upscaler, FPS né frame generation.", "Setzt die Qualitätszeilen und die Auflösung auf einmal. Upscaler, FPS und Frame Generation bleiben."}},
	{{"Calidad gráfica", "Graphics quality", "Qualidade gráfica", "Qualité graphique", "Qualità grafica", "Grafikqualität"}},
	{{"Controles", "Controls", "Controles", "Commandes", "Controlli", "Steuerung"}},
	{{"Sistema", "System", "Sistema", "Système", "Sistema", "System"}},
	{{"Tipo de mando", "Controller type", "Tipo de comando", "Type de manette", "Tipo di controller", "Controller-Typ"}},
	{{"Los botones que se muestran. Automático: los del mando conectado (Xbox o PlayStation).", "The buttons shown. Automatic: those of the connected controller (Xbox or PlayStation).", "Os botões mostrados. Automático: os do comando ligado (Xbox ou PlayStation).", "Les boutons affichés. Automatique : ceux de la manette branchée (Xbox ou PlayStation).", "I pulsanti mostrati. Automatico: quelli del controller collegato (Xbox o PlayStation).", "Die angezeigten Tasten. Automatisch: die des angeschlossenen Controllers (Xbox oder PlayStation)."}},
	{{"Modo ventana", "Windowed", "Modo janela", "Mode fenêtré", "Modalità finestra", "Fenstermodus"}},
	{{"Arriba / abajo: elegir   Intro / A: aceptar   Esc / B: cerrar la lista", "Up / down: choose   Enter / A: accept   Esc / B: close the list", "Cima / baixo: escolher   Enter / A: aceitar   Esc / B: fechar a lista", "Haut / bas : choisir   Entrée / A : valider   Échap / B : fermer la liste", "Su / giù: scegli   Invio / A: conferma   Esc / B: chiudi l'elenco", "Hoch / runter: wählen   Enter / A: bestätigen   Esc / B: Liste schließen"}},
	{{"Flechas / cruceta: moverse y cambiar   Q E / LB RB: pestañas   Intro / A: aceptar   Esc / B / F1: volver", "Arrows / D-pad: move and change   Q E / LB RB: tabs   Enter / A: accept   Esc / B / F1: back", "Setas / direcional: mover e mudar   Q E / LB RB: separadores   Enter / A: aceitar   Esc / B / F1: voltar", "Flèches / croix : bouger et changer   Q E / LB RB : onglets   Entrée / A : valider   Échap / B / F1 : retour", "Frecce / croce: muoviti e cambia   Q E / LB RB: schede   Invio / A: conferma   Esc / B / F1: indietro", "Pfeile / Steuerkreuz: bewegen und ändern   Q E / LB RB: Reiter   Enter / A: bestätigen   Esc / B / F1: zurück"}},
	{{"Precompilar shaders", "Precompile shaders", "Pré-compilar shaders", "Précompiler les shaders", "Precompila shader", "Shader vorkompilieren"}},
	{{"Precompilar", "Precompile", "Pré-compilar", "Précompiler", "Precompila", "Vorkompilieren"}},
	{{"Detener", "Stop", "Parar", "Arrêter", "Ferma", "Anhalten"}},
	{{"Shaders listos", "Shaders ready", "Shaders prontos", "Shaders prêts", "Shader pronti", "Shader bereit"}},
	{{"Shaders sin precompilar", "Shaders not precompiled", "Shaders não pré-compilados", "Shaders non précompilés", "Shader non precompilati", "Shader nicht vorkompiliert"}},
	{{"Precompilación detenida: lo hecho se guarda", "Precompile stopped: what is done is kept", "Pré-compilação parada: o que foi feito fica guardado", "Précompilation arrêtée : ce qui est fait est gardé", "Precompilazione fermata: il lavoro fatto resta", "Vorkompilierung angehalten: Erledigtes bleibt erhalten"}},
	{{"Precompilando shaders (%d de 4, %s): %u de %u", "Precompiling shaders (%d of 4, %s): %u of %u", "Pré-compilando shaders (%d de 4, %s): %u de %u", "Précompilation des shaders (%d sur 4, %s) : %u sur %u", "Precompilazione shader (%d di 4, %s): %u di %u", "Shader werden vorkompiliert (%d von 4, %s): %u von %u"}},
	{{"Leyendo el juego", "Reading the game", "Lendo o jogo", "Lecture du jeu", "Lettura del gioco", "Spiel wird gelesen"}},
	{{"Shaders", "Shaders", "Shaders", "Shaders", "Shader", "Shader"}},
	{{"Pipelines", "Pipelines", "Pipelines", "Pipelines", "Pipeline", "Pipelines"}},
	{{"Librerías", "Libraries", "Bibliotecas", "Bibliothèques", "Librerie", "Bibliotheken"}},
	{{"Prepara los shaders del juego para tu tarjeta gráfica y su driver (sin tirones al jugar). Se hace solo al abrir el lanzador si hay algo nuevo; con esto, otra vez. Puedes jugar mientras: al pulsar JUGAR se guarda lo hecho y el juego termina el resto en su pantalla de carga.", "Prepares the game's shaders for your graphics card and its driver (no stutter while playing). It runs by itself when the launcher opens and something is new; this runs it again. You can play meanwhile: PLAY keeps what is done and the game finishes the rest on its loading screen.", "Prepara os shaders do jogo para a tua placa gráfica e o seu driver (sem engasgos ao jogar). Faz-se sozinho ao abrir o lançador se houver algo novo; com isto, outra vez. Podes jogar entretanto: ao carregar em JOGAR guarda-se o feito e o jogo termina o resto no seu ecrã de carregamento.", "Prépare les shaders du jeu pour ta carte graphique et son pilote (pas de saccades en jeu). Cela se fait tout seul à l'ouverture du lanceur s'il y a du nouveau ; ceci le relance. Tu peux jouer pendant ce temps : JOUER garde ce qui est fait et le jeu termine le reste sur son écran de chargement.", "Prepara gli shader del gioco per la tua scheda video e il suo driver (niente scatti in gioco). Parte da solo all'apertura del launcher se c'è qualcosa di nuovo; questo lo rilancia. Puoi giocare intanto: GIOCA conserva il lavoro fatto e il gioco finisce il resto nella sua schermata di caricamento.", "Bereitet die Shader des Spiels für deine Grafikkarte und ihren Treiber vor (kein Ruckeln beim Spielen). Läuft von selbst, wenn der Launcher startet und etwas neu ist; hiermit erneut. Du kannst währenddessen spielen: SPIELEN behält das Erledigte, das Spiel macht den Rest im Ladebildschirm."}},
	{{"(sin elegir)", "(not chosen)", "(não escolhida)", "(non choisi)", "(non scelta)", "(nicht gewählt)"}},
	{{"Aceptar", "OK", "OK", "OK", "OK", "OK"}},
	{{"Ajustes", "Settings", "Definições", "Réglages", "Impostazioni", "Einstellungen"}},
	{{"Alcance RT de objetos", "RT range of objects", "Alcance RT dos objetos", "Portée RT des objets", "Portata RT degli oggetti", "RT-Reichweite Objekte"}},
	{{"Calidad del ray tracing", "Ray tracing quality", "Qualidade do ray tracing", "Qualité du ray tracing", "Qualità del ray tracing", "Raytracing-Qualität"}},
	{{"Alcance RT del escenario", "RT range of scenery", "Alcance RT do cenário", "Portée RT du décor", "Portata RT dello scenario", "RT-Reichweite Umgebung"}},
	{{"Alto", "High", "Alto", "Élevé", "Alto", "Hoch"}},
	{{"Medio", "Medium", "Médio", "Moyen", "Medio", "Mittel"}},
	{{"Bajo", "Low", "Baixo", "Bas", "Basso", "Niedrig"}},
	{{"Mínimo", "Minimum", "Mínimo", "Minimum", "Minimo", "Minimum"}},
	{{"Ultra", "Ultra", "Ultra", "Ultra", "Ultra", "Ultra"}},
	{{"Arriba / abajo: elegir   Intro / X: aceptar   Esc / Círculo: cerrar la lista", "Up / down: choose   Enter / Cross: accept   Esc / Circle: close the list", "Cima / baixo: escolher   Enter / X: aceitar   Esc / Círculo: fechar a lista", "Haut / bas : choisir   Entrée / Croix : valider   Échap / Rond : fermer la liste", "Su / giù: scegli   Invio / Croce: conferma   Esc / Cerchio: chiudi l'elenco", "Hoch / runter: wählen   Enter / Kreuz: übernehmen   Esc / Kreis: Liste schließen"}},
	{{"Automática", "Automatic", "Automática", "Automatique", "Automatica", "Automatisch"}},
	{{"Automático", "Automatic", "Automático", "Automatique", "Automatico", "Automatisch"}},
	{{"CARGANDO", "LOADING", "A CARREGAR", "CHARGEMENT", "CARICAMENTO", "LADEN"}},
	{{"Calidad", "Quality", "Qualidade", "Qualité", "Qualità", "Qualität"}},
	{{"Calidad del reescalado", "Upscaling quality", "Qualidade do upscaling", "Qualité de l'upscaling", "Qualità dell'upscaling", "Upscaling-Qualität"}},
	{{"Cambiar", "Change", "Mudar", "Changer", "Cambia", "Ändern"}},
	{{"Cambiar la carpeta del juego", "Change the game folder", "Mudar a pasta do jogo", "Changer le dossier du jeu", "Cambia la cartella del gioco", "Spielordner ändern"}},
	{{"Cancelar", "Cancel", "Cancelar", "Annuler", "Annulla", "Abbrechen"}},
	{{"Carpeta del juego", "Game folder", "Pasta do jogo", "Dossier du jeu", "Cartella del gioco", "Spielordner"}},
	{{"Carpeta del juego (la que tiene eboot.bin)", "Game folder (the one with eboot.bin)", "Pasta do jogo (a que tem eboot.bin)", "Dossier du jeu (celui avec eboot.bin)", "Cartella del gioco (quella con eboot.bin)", "Spielordner (der mit eboot.bin)"}},
	{{"Carpeta del juego sin elegir", "Game folder not chosen", "Pasta do jogo não escolhida", "Dossier du jeu non choisi", "Cartella del gioco non scelta", "Spielordner nicht gewählt"}},
	{{"Carpeta no válida", "Invalid folder", "Pasta inválida", "Dossier non valide", "Cartella non valida", "Ungültiger Ordner"}},
	{{"Cerrar el juego", "Close the game", "Fechar o jogo", "Fermer le jeu", "Chiudi il gioco", "Spiel beenden"}},
	{{"Desactivada", "Off", "Desativada", "Désactivée", "Disattivata", "Aus"}},
	{{"Desvanecido de objetos", "Object fade", "Desvanecimento de objetos", "Fondu des objets", "Dissolvenza oggetti", "Objekt-Ausblendung"}},
	{{"Desvanecido de personajes", "Character fade", "Desvanecimento de personagens", "Fondu des personnages", "Dissolvenza personaggi", "Figuren-Ausblendung"}},
	{{"Detalle de geometría cargado", "Loaded geometry detail", "Detalhe de geometria carregado", "Détail de géométrie chargé", "Dettaglio geometria caricato", "Geladenes Geometriedetail"}},
	{{"Distancia de dibujado", "Draw distance", "Distância de desenho", "Distance d'affichage", "Distanza di disegno", "Sichtweite"}},
	{{"Distancia de dibujado lejana", "Far draw distance", "Distância de desenho longe", "Distance d'affichage lointaine", "Distanza di disegno lontana", "Ferne Sichtweite"}},
	{{"Distancia de modelos lejanos", "Distant model range", "Distância de modelos longe", "Distance des modèles lointains", "Distanza modelli lontani", "Reichweite ferner Modelle"}},
	{{"El altavoz del DualSense.", "The DualSense speaker.", "O altifalante do DualSense.", "Le haut-parleur de la DualSense.", "L'altoparlante del DualSense.", "Der Lautsprecher des DualSense."}},
	{{"El idioma de este menú.", "The language of this menu.", "O idioma deste menu.", "La langue de ce menu.", "La lingua di questo menu.", "Die Sprache dieses Menüs."}},
	{{"El idioma de la consola: textos y voces del juego.", "The console language: the game's texts and voices.", "O idioma da consola: textos e vozes do jogo.", "La langue de la console : textes et voix du jeu.", "La lingua della console: testi e voci del gioco.", "Die Konsolensprache: Texte und Stimmen des Spiels."}},
	{{"Modo PS5 Pro del juego (PSSR), para los reescaladores. Aviso: puede cerrar el juego al arrancar.", "The game's PS5 Pro mode (PSSR), for the upscalers. Warning: it may close the game at startup.", "Modo PS5 Pro do jogo (PSSR), para os upscalers. Aviso: pode fechar o jogo ao arrancar.", "Mode PS5 Pro du jeu (PSSR), pour les upscalers. Attention : peut fermer le jeu au démarrage.", "Modalità PS5 Pro del gioco (PSSR), per gli upscaler. Attenzione: può chiudere il gioco all'avvio.", "PS5-Pro-Modus des Spiels (PSSR), für die Upscaler. Achtung: kann das Spiel beim Start schließen."}},
	{{"El modelo de DLSS. Automático: el del propio DLSS.", "The DLSS model. Automatic: DLSS's own.", "O modelo do DLSS. Automático: o do próprio DLSS.", "Le modèle DLSS. Automatique : celui du DLSS.", "Il modello DLSS. Automatico: quello del DLSS.", "Das DLSS-Modell. Automatisch: das von DLSS."}},
	{{"El tamaño en modo ventana.", "The size in windowed mode.", "O tamanho em modo janela.", "La taille en mode fenêtré.", "La dimensione in finestra.", "Die Größe im Fenstermodus."}},
	{{"Elegir", "Select", "Escolher", "Choisir", "Scegli", "Wählen"}},
	{{"Elegir carpeta...", "Choose folder...", "Escolher pasta...", "Choisir le dossier...", "Scegli cartella...", "Ordner wählen..."}},
	{{"Elige la carpeta del juego (la que tiene eboot.bin).", "Choose the game folder (the one with eboot.bin).", "Escolhe a pasta do jogo (a que tem eboot.bin).", "Choisis le dossier du jeu (celui avec eboot.bin).", "Scegli la cartella del gioco (quella con eboot.bin).", "Wähle den Spielordner (den mit eboot.bin)."}},
	{{"Elige un reescalador", "Choose an upscaler", "Escolhe um upscaler", "Choisis un upscaler", "Scegli un upscaler", "Wähle einen Upscaler"}},
	{{"Elige una tecnología primero", "Choose a technology first", "Escolhe primeiro uma tecnologia", "Choisis d'abord une technologie", "Scegli prima una tecnologia", "Wähle zuerst eine Technik"}},
	{{"Enciende o apaga la frame generation al momento.", "Turns frame generation on or off right away.", "Liga ou desliga a frame generation na hora.", "Active ou coupe la frame generation tout de suite.", "Accende o spegne subito la frame generation.", "Schaltet Frame Generation sofort an oder aus."}},
	{{"Equilibrada", "Balanced", "Equilibrada", "Équilibrée", "Bilanciata", "Ausgewogen"}},
	{{"Esa carpeta no tiene eboot.bin. Elige la carpeta del juego.", "That folder has no eboot.bin. Choose the game folder.", "Essa pasta não tem eboot.bin. Escolhe a pasta do jogo.", "Ce dossier n'a pas d'eboot.bin. Choisis le dossier du jeu.", "Quella cartella non ha eboot.bin. Scegli la cartella del gioco.", "Dieser Ordner hat kein eboot.bin. Wähle den Spielordner."}},
	{{"Esc: saltar la preparación", "Esc: skip the preparation", "Esc: saltar a preparação", "Échap : passer la préparation", "Esc: salta la preparazione", "Esc: Vorbereitung überspringen"}},
	{{"Falta la carpeta del juego", "Game folder missing", "Falta a pasta do jogo", "Dossier du jeu manquant", "Manca la cartella del gioco", "Spielordner fehlt"}},
	{{"Flechas / cruceta: moverse y cambiar   Q E / L1 R1: pestañas   Intro / X: aceptar   Esc / Círculo / F1: volver", "Arrows / D-pad: move and change   Q E / L1 R1: tabs   Enter / X: accept   Esc / Circle / F1: back", "Setas / D-pad: mover e mudar   Q E / L1 R1: separadores   Enter / X: aceitar   Esc / Círculo / F1: voltar", "Flèches / croix : bouger et changer   Q E / L1 R1 : onglets   Entrée / X : valider   Échap / Rond / F1 : retour", "Frecce / croce: muovi e cambia   Q E / L1 R1: schede   Invio / X: conferma   Esc / Cerchio / F1: indietro", "Pfeile / Steuerkreuz: bewegen und ändern   Q E / L1 R1: Reiter   Enter / X: übernehmen   Esc / Kreis / F1: zurück"}},
	{{"Fotogramas mostrados por cada fotograma real.", "Frames shown for each real frame.", "Fotogramas mostrados por cada fotograma real.", "Images affichées pour chaque image réelle.", "Fotogrammi mostrati per ogni fotogramma reale.", "Angezeigte Bilder pro echtem Bild."}},
	{{"Frame generation", "Frame generation", "Frame generation", "Frame generation", "Frame generation", "Frame Generation"}},
	{{"Frame generation ahora", "Frame generation now", "Frame generation agora", "Frame generation maintenant", "Frame generation ora", "Frame Generation jetzt"}},
	{{"Frecuencia de la consola", "Console refresh rate", "Frequência da consola", "Fréquence de la console", "Frequenza della console", "Konsolen-Bildrate"}},
	{{"Genera fotogramas intermedios. En el juego, el menú F1 la enciende y apaga.", "Generates in-between frames. In game, the F1 menu turns it on and off.", "Gera fotogramas intermédios. No jogo, o menu F1 liga e desliga.", "Génère des images intermédiaires. En jeu, le menu F1 l'active ou la coupe.", "Genera fotogrammi intermedi. In gioco, il menu F1 la accende e spegne.", "Erzeugt Zwischenbilder. Im Spiel schaltet das F1-Menü sie an und aus."}},
	{{"Guardado en settings.ini", "Saved to settings.ini", "Guardado em settings.ini", "Enregistré dans settings.ini", "Salvato in settings.ini", "In settings.ini gespeichert"}},
	{{"Guardado. Se aplica al reiniciar el juego.", "Saved. Applies when the game restarts.", "Guardado. Aplica-se ao reiniciar o jogo.", "Enregistré. S'applique au redémarrage du jeu.", "Salvato. Si applica al riavvio del gioco.", "Gespeichert. Gilt nach dem Neustart des Spiels."}},
	{{"Idioma del juego", "Game language", "Idioma do jogo", "Langue du jeu", "Lingua del gioco", "Spielsprache"}},
	{{"Idioma del menú", "Menu language", "Idioma do menu", "Langue du menu", "Lingua del menu", "Menüsprache"}},
	{{"Imagen", "Image", "Imagem", "Image", "Immagine", "Bild"}},
	{{"Intro", "Enter", "Enter", "Entrée", "Invio", "Enter"}},
	{{"JUGAR", "PLAY", "JOGAR", "JOUER", "GIOCA", "SPIELEN"}},
	{{"Juego", "Game", "Jogo", "Jeu", "Gioco", "Spiel"}},
	{{"Juego encontrado", "Game found", "Jogo encontrado", "Jeu trouvé", "Gioco trovato", "Spiel gefunden"}},
	{{"Jugar igualmente", "Play anyway", "Jogar mesmo assim", "Jouer quand même", "Gioca comunque", "Trotzdem spielen"}},
	{{"La carpeta con eboot.bin. Pide confirmación antes de cambiarla.", "The folder with eboot.bin. Asks before changing it.", "A pasta com eboot.bin. Pede confirmação antes de a mudar.", "Le dossier avec eboot.bin. Demande confirmation avant de le changer.", "La cartella con eboot.bin. Chiede conferma prima di cambiarla.", "Der Ordner mit eboot.bin. Fragt vor dem Ändern nach."}},
	{{"La frecuencia vblank de la PS5 virtual.", "The virtual PS5's vblank rate.", "A frequência vblank da PS5 virtual.", "La fréquence vblank de la PS5 virtuelle.", "La frequenza vblank della PS5 virtuale.", "Die VBlank-Frequenz der virtuellen PS5."}},
	{{"La fuerza de la vibración. Select (o Tab) = panel táctil.", "How strong the vibration is. Select (or Tab) = touch pad.", "A força da vibração. Select (ou Tab) = painel tátil.", "La force de la vibration. Select (ou Tab) = pavé tactile.", "La forza della vibrazione. Select (o Tab) = touchpad.", "Die Stärke der Vibration. Select (oder Tab) = Touchpad."}},
	{{"La fuerza de la vibración.", "How strong the vibration is.", "A força da vibração.", "La force de la vibration.", "La forza della vibrazione.", "Die Stärke der Vibration."}},
	{{"La nitidez del reescalador.", "The upscaler's sharpness.", "A nitidez do upscaler.", "La netteté de l'upscaler.", "La nitidezza dell'upscaler.", "Die Schärfe des Upscalers."}},
	{{"La resolución de tele que se le dice al juego.", "The TV resolution the game is told.", "A resolução de TV que se diz ao jogo.", "La résolution TV annoncée au jeu.", "La risoluzione TV comunicata al gioco.", "Die TV-Auflösung, die das Spiel gemeldet bekommt."}},
	{{"Buscando los shaders en los archivos del juego", "Finding the shaders in the game files", "A procurar os shaders nos ficheiros do jogo", "Recherche des shaders dans les fichiers du jeu", "Ricerca degli shader nei file del gioco", "Shader werden in den Spieldateien gesucht"}},
	{{"Leyendo la caché de shaders", "Reading the shader cache", "A ler a cache de shaders", "Lecture du cache de shaders", "Lettura della cache degli shader", "Shader-Cache wird gelesen"}},
	{{"Lista", "List", "Lista", "Liste", "Elenco", "Liste"}},
	{{"Los ajustes de Imagen no se aplicarán en esta partida.", "The Image settings will not apply this session.", "As definições de Imagem não se aplicam nesta sessão.", "Les réglages Image ne s'appliqueront pas cette fois.", "Le impostazioni Immagine non verranno applicate stavolta.", "Die Bild-Einstellungen gelten diesmal nicht."}},
	{{"Mandos", "Controllers", "Comandos", "Manettes", "Controller", "Controller"}},
	{{"Memoria de geometría", "Geometry memory", "Memória de geometria", "Mémoire de géométrie", "Memoria geometria", "Geometriespeicher"}},
	{{"Modo PS5 Pro", "PS5 Pro mode", "Modo PS5 Pro", "Mode PS5 Pro", "Modalità PS5 Pro", "PS5-Pro-Modus"}},
	{{"Modo gráfico", "Graphics mode", "Modo gráfico", "Mode graphique", "Modalità grafica", "Grafikmodus"}},
	{{"Multiplicador", "Multiplier", "Multiplicador", "Multiplicateur", "Moltiplicatore", "Multiplikator"}},
	{{"Nativa (AA)", "Native (AA)", "Nativa (AA)", "Native (AA)", "Nativa (AA)", "Nativ (AA)"}},
	{{"Nitidez", "Sharpness", "Nitidez", "Netteté", "Nitidezza", "Schärfe"}},
	{{"No", "No", "Não", "Non", "No", "Nein"}},
	{{"Sí", "Yes", "Sim", "Oui", "Sì", "Ja"}},
	{{"No (recomendado)", "No (recommended)", "Não (recomendado)", "Non (recommandé)", "No (consigliato)", "Nein (empfohlen)"}},
	{{"No se pudo escribir commandline.txt", "Could not write commandline.txt", "Não foi possível escrever commandline.txt", "Impossible d'écrire commandline.txt", "Impossibile scrivere commandline.txt", "commandline.txt konnte nicht geschrieben werden"}},
	{{"No se pudo escribir settings.ini (¿carpeta de solo lectura?):", "Could not write settings.ini (read-only folder?):", "Não foi possível escrever settings.ini (pasta só de leitura?):", "Impossible d'écrire settings.ini (dossier en lecture seule ?) :", "Impossibile scrivere settings.ini (cartella di sola lettura?):", "settings.ini konnte nicht geschrieben werden (schreibgeschützter Ordner?):"}},
	{{"No se pudo guardar", "Could not save", "Não foi possível guardar", "Impossible d'enregistrer", "Impossibile salvare", "Speichern fehlgeschlagen"}},
	{{"OPCIONES", "OPTIONS", "OPÇÕES", "OPTIONS", "OPZIONI", "OPTIONEN"}},
	{{"Oculta el cursor del ratón tras 2 segundos quieto.", "Hides the mouse cursor after 2 seconds idle.", "Esconde o cursor do rato após 2 segundos parado.", "Cache le curseur après 2 secondes d'inactivité.", "Nasconde il cursore dopo 2 secondi fermo.", "Blendet den Mauszeiger nach 2 Sekunden Ruhe aus."}},
	{{"Ocultar el cursor", "Hide the cursor", "Esconder o cursor", "Masquer le curseur", "Nascondi il cursore", "Mauszeiger ausblenden"}},
	{{"Detalle de materiales", "Material detail", "Detalhe dos materiais", "Détail des matériaux", "Dettaglio dei materiali", "Materialdetail"}},
	{{"Distancia con relieve en suelos y paredes (texturas con desplazamiento). Más bajo: más FPS.", "Distance with relief on floors and walls (displaced textures). Lower: more FPS.", "Distância com relevo em chãos e paredes (texturas com deslocamento). Mais baixo: mais FPS.", "Distance du relief des sols et murs (textures à déplacement). Plus bas : plus de FPS.", "Distanza con rilievo su pavimenti e muri (texture con displacement). Più basso: più FPS.", "Distanz mit Relief auf Böden und Wänden (Displacement-Texturen). Niedriger: mehr FPS."}},
	{{"Teselado de materiales", "Material tessellation", "Tesselação dos materiais", "Tessellation des matériaux", "Tassellazione dei materiali", "Material-Tessellierung"}},
	{{"Distancia con teselado de superficies. Más bajo: menos geometría generada, más FPS en la GPU.", "Distance with surface tessellation. Lower: less generated geometry, more GPU FPS.", "Distância com tesselação de superfícies. Mais baixo: menos geometria gerada, mais FPS na GPU.", "Distance de tessellation des surfaces. Plus bas : moins de géométrie générée, plus de FPS GPU.", "Distanza con tassellazione delle superfici. Più basso: meno geometria generata, più FPS sulla GPU.", "Distanz mit Oberflächen-Tessellierung. Niedriger: weniger erzeugte Geometrie, mehr GPU-FPS."}},
	{{"RT de personajes", "Character RT", "RT de personagens", "RT des personnages", "RT dei personaggi", "RT der Figuren"}},
	{{"Hasta dónde los personajes animados entran en el ray tracing. Más bajo: menos coste de animación, más FPS.", "How far animated characters enter ray tracing. Lower: less animation cost, more FPS.", "Até onde as personagens animadas entram no ray tracing. Mais baixo: menos custo de animação, mais FPS.", "Jusqu'où les personnages animés entrent dans le ray tracing. Plus bas : moins de coût d'animation, plus de FPS.", "Fin dove i personaggi animati entrano nel ray tracing. Più basso: meno costo di animazione, più FPS.", "Wie weit animierte Figuren ins Raytracing kommen. Niedriger: weniger Animationskosten, mehr FPS."}},
	{{"Iluminación de efectos", "Effects lighting", "Iluminação de efeitos", "Éclairage des effets", "Illuminazione degli effetti", "Effektbeleuchtung"}},
	{{"Muestras de luz de las partículas (humo, chispas). Más bajo: más FPS en peleas.", "Light samples of particles (smoke, sparks). Lower: more FPS in fights.", "Amostras de luz das partículas (fumo, faíscas). Mais baixo: mais FPS em lutas.", "Échantillons de lumière des particules (fumée, étincelles). Plus bas : plus de FPS en combat.", "Campioni di luce delle particelle (fumo, scintille). Più basso: più FPS nei combattimenti.", "Lichtproben der Partikel (Rauch, Funken). Niedriger: mehr FPS im Kampf."}},
	{{"Optimizado", "Optimized", "Otimizado", "Optimisé", "Ottimizzato", "Optimiert"}},
	{{"PC bajos recursos", "Low-end PC", "PC de poucos recursos", "PC modeste", "PC poco potente", "Schwacher PC"}},
	{{"PS5 Calidad", "PS5 Quality", "PS5 Qualidade", "PS5 Qualité", "PS5 Qualità", "PS5 Qualität"}},
	{{"PS5 Rendimiento", "PS5 Performance", "PS5 Desempenho", "PS5 Performance", "PS5 Prestazioni", "PS5 Leistung"}},
	{{"PSSR lineal", "Linear PSSR", "PSSR linear", "PSSR linéaire", "PSSR lineare", "PSSR linear"}},
	{{"Pantalla", "Display", "Ecrã", "Affichage", "Schermo", "Anzeige"}},
	{{"Pantalla completa", "Full screen", "Ecrã inteiro", "Plein écran", "Schermo intero", "Vollbild"}},
	{{"Pasa por una fila para ver qué hace.", "Move over a row to see what it does.", "Passa por uma linha para ver o que faz.", "Survole une ligne pour voir ce qu'elle fait.", "Passa su una riga per vedere cosa fa.", "Gehe auf eine Zeile, um zu sehen, was sie tut."}},
	{{"Personalizado", "Custom", "Personalizado", "Personnalisé", "Personalizzato", "Benutzerdefiniert"}},
	{{"Pone las filas de Imagen y la resolución 3D de una vez. No toca el reescalador, FPS ni frame generation.", "Sets the Image rows and the 3D resolution at once. Leaves the upscaler, FPS and frame generation alone.", "Define as linhas de Imagem e a resolução 3D de uma vez. Não mexe no upscaler, FPS nem frame gen.", "Règle les lignes Image et la résolution 3D d'un coup. Ne touche ni l'upscaler, ni les FPS, ni la frame gen.", "Imposta le righe Immagine e la risoluzione 3D insieme. Non tocca upscaler, FPS né frame generation.", "Setzt die Bild-Zeilen und die 3D-Auflösung auf einmal. Upscaler, FPS und Frame Gen bleiben."}},
	{{"Resolución 3D", "3D resolution", "Resolução 3D", "Résolution 3D", "Risoluzione 3D", "3D-Auflösung"}},
	{{"La resolución a la que dibuja el juego. El reescalador la lleva a tu pantalla.", "The resolution the game renders at. The upscaler takes it to your screen.", "A resolução a que o jogo desenha. O upscaler leva-a ao teu ecrã.", "La résolution de rendu du jeu. L'upscaler la porte à ton écran.", "La risoluzione a cui disegna il gioco. L'upscaler la porta al tuo schermo.", "Die Auflösung, in der das Spiel rendert. Der Upscaler bringt sie auf deinen Bildschirm."}},
	{{"Preparando pipelines", "Preparing pipelines", "A preparar pipelines", "Préparation des pipelines", "Preparazione pipeline", "Pipelines werden vorbereitet"}},
	{{"Preparando shaders", "Preparing shaders", "A preparar shaders", "Préparation des shaders", "Preparazione shader", "Shader werden vorbereitet"}},
	{{"Preset de DLSS", "DLSS preset", "Preset do DLSS", "Préréglage DLSS", "Preset DLSS", "DLSS-Preset"}},
	{{"Pulsa otra vez para cerrar (se pierde lo no guardado)", "Press again to close (unsaved progress is lost)", "Prime outra vez para fechar (perde-se o não guardado)", "Appuie encore pour fermer (le non-sauvegardé est perdu)", "Premi di nuovo per chiudere (si perde il non salvato)", "Erneut drücken zum Beenden (Ungespeichertes geht verloren)"}},
	{{"Radio de objetos visibles", "Visible object radius", "Raio de objetos visíveis", "Rayon des objets visibles", "Raggio oggetti visibili", "Radius sichtbarer Objekte"}},
	{{"Reescalado", "Upscaling", "Upscaling", "Upscaling", "Upscaling", "Upscaling"}},
	{{"Reescalador", "Upscaler", "Upscaler", "Upscaler", "Upscaler", "Upscaler"}},
	{{"Rendimiento", "Performance", "Desempenho", "Performance", "Prestazioni", "Leistung"}},
	{{"Ultra rendimiento", "Ultra performance", "Ultra desempenho", "Ultra performance", "Ultra prestazioni", "Ultra-Leistung"}},
	{{"Requiere el Modo PS5 Pro", "Needs PS5 Pro mode", "Requer o modo PS5 Pro", "Nécessite le mode PS5 Pro", "Richiede la modalità PS5 Pro", "Braucht den PS5-Pro-Modus"}},
	{{"Ray tracing del juego. No: lo quita entero (reflejos, sombras, AO y BVH); usa SSR y sombras normales.", "The game's ray tracing. No: removes it entirely (reflections, shadows, AO, BVH); uses SSR and normal shadows.", "Ray tracing do jogo. Não: remove-o por completo (reflexos, sombras, AO e BVH); usa SSR e sombras normais.", "Ray tracing du jeu. Non : le retire en entier (reflets, ombres, AO, BVH) ; SSR et ombres normales.", "Ray tracing del gioco. No: lo toglie del tutto (riflessi, ombre, AO e BVH); usa SSR e ombre normali.", "Raytracing des Spiels. Nein: komplett aus (Spiegelungen, Schatten, AO, BVH); SSR und normale Schatten."}},
	{{"Resolución a la que dibuja el juego bajo la del modo. Rendimiento: más FPS, menos nitidez.", "Resolution the game draws at below the mode's. Performance: more FPS, less sharpness.", "Resolução em que o jogo desenha abaixo da do modo. Desempenho: mais FPS, menos nitidez.", "Résolution de rendu sous celle du mode. Performance : plus de FPS, moins net.", "Risoluzione di disegno sotto quella della modalità. Prestazioni: più FPS, meno nitidezza.", "Renderauflösung unter der des Modus. Leistung: mehr FPS, weniger Schärfe."}},
	{{"Resolución interna del juego", "Game internal resolution", "Resolução interna do jogo", "Résolution interne du jeu", "Risoluzione interna del gioco", "Interne Auflösung des Spiels"}},
	{{"Tamaño al que el juego hace efectos, HUD y composición. Más baja = más FPS.", "Size the game renders effects, HUD and composition at. Lower = more FPS.", "Tamanho em que o jogo faz efeitos, HUD e composição. Mais baixa = mais FPS.", "Taille des effets, du HUD et de la composition du jeu. Plus basse = plus de FPS.", "Dimensione di effetti, HUD e composizione del gioco. Più bassa = più FPS.", "Größe für Effekte, HUD und Komposition des Spiels. Niedriger = mehr FPS."}},
	{{"Resolución de la ventana", "Window resolution", "Resolução da janela", "Résolution de la fenêtre", "Risoluzione della finestra", "Fensterauflösung"}},
	{{"Resolución de salida del juego", "Game output resolution", "Resolução de saída do jogo", "Résolution de sortie du jeu", "Risoluzione di uscita del gioco", "Ausgabeauflösung des Spiels"}},
	{{"Restablecer", "Reset", "Repor", "Réinitialiser", "Ripristina", "Zurücksetzen"}},
	{{"Restablecer ajustes", "Reset settings", "Repor definições", "Réinitialiser les réglages", "Ripristina impostazioni", "Einstellungen zurücksetzen"}},
	{{"SALIR", "EXIT", "SAIR", "QUITTER", "ESCI", "BEENDEN"}},
	{{"Salir", "Exit", "Sair", "Quitter", "Esci", "Beenden"}},
	{{"Saltar el lanzador", "Skip the launcher", "Saltar o launcher", "Passer le lanceur", "Salta il launcher", "Launcher überspringen"}},
	{{"Se aplica al reiniciar el juego", "Applies when the game restarts", "Aplica-se ao reiniciar o jogo", "S'applique au redémarrage du jeu", "Si applica al riavvio del gioco", "Gilt nach dem Neustart des Spiels"}},
	{{"Sección", "Section", "Secção", "Section", "Sezione", "Bereich"}},
	{{"Shaders listos", "Shaders ready", "Shaders prontos", "Shaders prêts", "Shader pronti", "Shader bereit"}},
	{{"Sin límite (tearing)", "Unlimited (tearing)", "Sem limite (tearing)", "Illimité (tearing)", "Illimitato (tearing)", "Unbegrenzt (Tearing)"}},
	{{"Sin reescalador (salida del juego)", "No upscaler (the game's output)", "Sem upscaler (saída do jogo)", "Sans upscaler (sortie du jeu)", "Nessun upscaler (uscita del gioco)", "Kein Upscaler (Ausgabe vom Spiel)"}},
	{{"Sincronización vertical", "Vertical sync", "Sincronização vertical", "Synchro verticale", "Sincronia verticale", "Vertikale Synchronisation"}},
	{{"Solo con XeSS o FSR 4", "Only with XeSS or FSR 4", "Só com XeSS ou FSR 4", "Seulement avec XeSS ou FSR 4", "Solo con XeSS o FSR 4", "Nur mit XeSS oder FSR 4"}},
	{{"Solo con el reescalador NVIDIA DLSS", "Only with the NVIDIA DLSS upscaler", "Só com o upscaler NVIDIA DLSS", "Seulement avec l'upscaler NVIDIA DLSS", "Solo con l'upscaler NVIDIA DLSS", "Nur mit dem Upscaler NVIDIA DLSS"}},
	{{"Solo gráficas NVIDIA", "NVIDIA GPUs only", "Só placas NVIDIA", "Cartes NVIDIA uniquement", "Solo schede NVIDIA", "Nur NVIDIA-Grafikkarten"}},
	{{"solo NVIDIA", "NVIDIA only", "só NVIDIA", "NVIDIA seulement", "solo NVIDIA", "nur NVIDIA"}},
	{{"Sombras de contacto de luces", "Light contact shadows", "Sombras de contacto das luzes", "Ombres de contact des lumières", "Ombre di contatto delle luci", "Kontaktschatten von Lichtern"}},
	{{"Nivel de detalle de geometría", "Geometry level of detail", "Nível de detalhe da geometria", "Niveau de détail de la géométrie", "Livello di dettaglio della geometria", "Geometrie-Detailstufe"}},
	{{"Distancia a la que los modelos bajan de detalle. Lo que cambia el juego entre sus modos.", "Distance at which models lose detail. What the game changes between its modes.", "Distância a que os modelos perdem detalhe. O que o jogo muda entre os seus modos.", "Distance à laquelle les modèles perdent du détail. Ce que le jeu change entre ses modes.", "Distanza a cui i modelli perdono dettaglio. Ciò che il gioco cambia tra le sue modalità.", "Entfernung, ab der Modelle Details verlieren. Das ändert das Spiel zwischen seinen Modi."}},
	{{"Nivel de detalle general", "General level of detail", "Nível de detalhe geral", "Niveau de détail général", "Livello di dettaglio generale", "Allgemeine Detailstufe"}},
	{{"Detalle a distancia de todo lo que no es geometría (efectos, vegetación...). Más alto: más GPU.", "Distance detail of everything that is not geometry (effects, foliage...). Higher: more GPU.", "Detalhe à distância de tudo o que não é geometria (efeitos, vegetação...). Mais alto: mais GPU.", "Détail à distance de tout ce qui n'est pas géométrie (effets, végétation...). Plus haut : plus de GPU.", "Dettaglio a distanza di tutto ciò che non è geometria (effetti, vegetazione...). Più alto: più GPU.", "Fern-Detail von allem außer Geometrie (Effekte, Vegetation...). Höher: mehr GPU."}},
	{{"Cascadas de sombras", "Shadow cascades", "Cascatas de sombras", "Cascades d'ombres", "Cascate d'ombra", "Schattenkaskaden"}},
	{{"Cascadas de sombras del sol que se quitan. 0: todas (máximo del juego). Más: más FPS.", "Sun shadow cascades removed. 0: all of them (the game's maximum). More: more FPS.", "Cascatas de sombras do sol que se retiram. 0: todas (máximo do jogo). Mais: mais FPS.", "Cascades d'ombres du soleil retirées. 0 : toutes (maximum du jeu). Plus : plus de FPS.", "Cascate d'ombra del sole rimosse. 0: tutte (massimo del gioco). Di più: più FPS.", "Entfernte Sonnenschatten-Kaskaden. 0: alle (Maximum des Spiels). Mehr: mehr FPS."}},
	{{"Distancia de sombras", "Shadow distance", "Distância das sombras", "Distance des ombres", "Distanza delle ombre", "Schattenentfernung"}},
	{{"Hasta dónde se dibujan las sombras. Más alto: sombras más lejos, más GPU.", "How far shadows are drawn. Higher: shadows further away, more GPU.", "Até onde se desenham as sombras. Mais alto: sombras mais longe, mais GPU.", "Jusqu'où les ombres sont dessinées. Plus haut : ombres plus loin, plus de GPU.", "Fin dove vengono disegnate le ombre. Più alto: ombre più lontane, più GPU.", "Wie weit Schatten gezeichnet werden. Höher: Schatten weiter weg, mehr GPU."}},
	{{"Distancia de niebla volumétrica", "Volumetric fog distance", "Distância do nevoeiro volumétrico", "Distance du brouillard volumétrique", "Distanza della nebbia volumetrica", "Entfernung des Volumennebels"}},
	{{"Alcance de la niebla y los haces de luz. Más alto: más profundidad, más GPU.", "Reach of fog and light shafts. Higher: more depth, more GPU.", "Alcance do nevoeiro e dos feixes de luz. Mais alto: mais profundidade, mais GPU.", "Portée du brouillard et des rayons de lumière. Plus haut : plus de profondeur, plus de GPU.", "Portata della nebbia e dei fasci di luce. Più alto: più profondità, più GPU.", "Reichweite von Nebel und Lichtstrahlen. Höher: mehr Tiefe, mehr GPU."}},
	{{"Salpicaduras de lluvia", "Rain splashes", "Salpicos de chuva", "Éclaboussures de pluie", "Schizzi di pioggia", "Regenspritzer"}},
	{{"Distancia de las salpicaduras sobre superficies mojadas. Más alto: más efectos.", "Distance of splashes on wet surfaces. Higher: more effects.", "Distância dos salpicos em superfícies molhadas. Mais alto: mais efeitos.", "Distance des éclaboussures sur les surfaces mouillées. Plus haut : plus d'effets.", "Distanza degli schizzi sulle superfici bagnate. Più alto: più effetti.", "Entfernung der Spritzer auf nassen Flächen. Höher: mehr Effekte."}},
	{{"Distancia de partículas de clima", "Weather particle distance", "Distância das partículas de clima", "Distance des particules météo", "Distanza delle particelle meteo", "Entfernung der Wetterpartikel"}},
	{{"Hasta dónde se ven lluvia y nieve. Más alto: clima más lejos, más GPU.", "How far rain and snow are seen. Higher: weather further away, more GPU.", "Até onde se vê chuva e neve. Mais alto: clima mais longe, mais GPU.", "Jusqu'où on voit la pluie et la neige. Plus haut : météo plus loin, plus de GPU.", "Fin dove si vedono pioggia e neve. Più alto: meteo più lontano, più GPU.", "Wie weit Regen und Schnee sichtbar sind. Höher: Wetter weiter weg, mehr GPU."}},
	{{"Densidad de partículas de clima", "Weather particle density", "Densidade das partículas de clima", "Densité des particules météo", "Densità delle particelle meteo", "Dichte der Wetterpartikel"}},
	{{"Cantidad de gotas y copos. Más alto: lluvia y nieve más densas, más GPU.", "Amount of drops and flakes. Higher: denser rain and snow, more GPU.", "Quantidade de gotas e flocos. Mais alto: chuva e neve mais densas, mais GPU.", "Quantité de gouttes et de flocons. Plus haut : pluie et neige plus denses, plus de GPU.", "Quantità di gocce e fiocchi. Più alto: pioggia e neve più fitte, più GPU.", "Menge an Tropfen und Flocken. Höher: dichterer Regen und Schnee, mehr GPU."}},
	{{"Saltar intro", "Skip intro", "Saltar introdução", "Passer l'intro", "Salta intro", "Intro überspringen"}},
	{{"Sin los vídeos de logos y avisos del arranque: directo al menú principal.", "No startup logo and notice videos: straight to the main menu.", "Sem os vídeos de logótipos e avisos do arranque: direto ao menu principal.", "Sans les vidéos de logos et d'avertissements au démarrage : direct au menu principal.", "Senza i video di loghi e avvisi all'avvio: dritto al menu principale.", "Ohne Logo- und Hinweisvideos beim Start: direkt ins Hauptmenü."}},
	{{"Sombras de objetos rompibles", "Breakable object shadows", "Sombras de objetos destrutíveis", "Ombres des objets destructibles", "Ombre degli oggetti distruttibili", "Schatten zerstörbarer Objekte"}},
	{{"Sustituye al PSSR del juego. Solo con el Modo PS5 Pro (sección Pantalla).", "Replaces the game's PSSR. Only with PS5 Pro mode (Display section).", "Substitui o PSSR do jogo. Só com o modo PS5 Pro (secção Ecrã).", "Remplace le PSSR du jeu. Seulement en mode PS5 Pro (section Affichage).", "Sostituisce il PSSR del gioco. Solo in modalità PS5 Pro (sezione Schermo).", "Ersetzt das PSSR des Spiels. Nur im PS5-Pro-Modus (Bereich Anzeige)."}},
	{{"Sí: sin cortes de imagen, algo más de retraso. Sin límite: el menor retraso, con cortes.", "Yes: no tearing, a bit more lag. Unlimited: the lowest lag, with tearing.", "Sim: sem cortes de imagem, um pouco mais de atraso. Sem limite: menor atraso, com cortes.", "Oui : pas de déchirure, un peu plus de latence. Illimité : latence minimale, avec déchirure.", "Sì: niente tearing, un po' più di ritardo. Illimitato: ritardo minimo, con tearing.", "Ja: kein Tearing, etwas mehr Verzögerung. Unbegrenzt: geringste Verzögerung, mit Tearing."}},
	{{"Tecnología", "Technology", "Tecnologia", "Technologie", "Tecnologia", "Technik"}},
	{{"Todo como recién instalado, salvo la carpeta del juego y el idioma del menú. Pide confirmación.", "All as freshly installed, except the game folder and menu language. Asks first.", "Tudo como acabado de instalar, exceto a pasta do jogo e o idioma do menu. Pede confirmação.", "Tout comme à l'installation, sauf le dossier du jeu et la langue du menu. Demande confirmation.", "Tutto come appena installato, tranne cartella del gioco e lingua del menu. Chiede conferma.", "Alles wie frisch installiert, außer Spielordner und Menüsprache. Fragt vorher nach."}},
	{{"Todos los ajustes vuelven a los de serie, salvo la carpeta del juego y el idioma del menú.", "Every setting goes back to default, except the game folder and the menu language.", "Todas as definições voltam ao padrão, exceto a pasta do jogo e o idioma do menu.", "Tous les réglages reviennent par défaut, sauf le dossier du jeu et la langue du menu.", "Tutte le impostazioni tornano predefinite, tranne la cartella del gioco e la lingua del menu.", "Alle Einstellungen zurück auf Standard, außer Spielordner und Menüsprache."}},
	{{"VOLVER", "BACK", "VOLTAR", "RETOUR", "INDIETRO", "ZURÜCK"}},
	{{"Ventana sin bordes a pantalla completa. F11 o Alt+Intro la cambian en el juego. Teclas: F1 menú, F8 métricas, F10 perfilador.", "Borderless full-screen window. F11 or Alt+Enter switch it in game. Keys: F1 menu, F8 metrics, F10 profiler.", "Janela sem bordas em ecrã inteiro. F11 ou Alt+Enter mudam no jogo. Teclas: F1 menu, F8 métricas, F10 perfilador.", "Fenêtre sans bordure en plein écran. F11 ou Alt+Entrée en jeu. Touches : F1 menu, F8 statistiques, F10 profileur.", "Finestra senza bordi a schermo intero. F11 o Alt+Invio in gioco. Tasti: F1 menu, F8 metriche, F10 profiler.", "Randloses Vollbildfenster. F11 oder Alt+Enter im Spiel. Tasten: F1 Menü, F8 Messwerte, F10 Profiler."}},
	{{"Vibración del mando", "Controller vibration", "Vibração do comando", "Vibration de la manette", "Vibrazione del controller", "Controller-Vibration"}},
	{{"Volumen del juego", "Game volume", "Volume do jogo", "Volume du jeu", "Volume del gioco", "Spiellautstärke"}},
	{{"Sube el sonido del juego por encima del máximo, con limitador para que no distorsione.", "Raises the game's sound above its maximum, with a limiter so it does not distort.", "Sobe o som do jogo acima do máximo, com limitador para não distorcer.", "Monte le son du jeu au-delà du maximum, avec un limiteur pour éviter la distorsion.", "Alza l'audio del gioco oltre il massimo, con un limitatore per non distorcere.", "Hebt den Spielton über das Maximum, mit Begrenzer gegen Verzerrung."}},
	{{"Volumen del altavoz del mando", "Controller speaker volume", "Volume do altifalante do comando", "Volume du haut-parleur de la manette", "Volume altoparlante del controller", "Lautstärke Controller-Lautsprecher"}},
	{{"Volver", "Back", "Voltar", "Retour", "Indietro", "Zurück"}},
	{{"Volver al juego", "Back to the game", "Voltar ao jogo", "Retour au jeu", "Torna al gioco", "Zurück zum Spiel"}},
	{{"Wolverine.exe va directo al juego. Para volver: saltar_lanzador=0 en settings.ini.", "Wolverine.exe goes straight to the game. To undo: saltar_lanzador=0 in settings.ini.", "Wolverine.exe vai direto ao jogo. Para voltar: saltar_lanzador=0 em settings.ini.", "Wolverine.exe lance directement le jeu. Pour annuler : saltar_lanzador=0 dans settings.ini.", "Wolverine.exe va dritto al gioco. Per tornare: saltar_lanzador=0 in settings.ini.", "Wolverine.exe startet direkt das Spiel. Rückgängig: saltar_lanzador=0 in settings.ini."}},
	{{"¿Elegir otra carpeta del juego? La actual:", "Choose another game folder? The current one:", "Escolher outra pasta do jogo? A atual:", "Choisir un autre dossier du jeu ? L'actuel :", "Scegliere un'altra cartella del gioco? Quella attuale:", "Einen anderen Spielordner wählen? Der aktuelle:"}},
	{{"¿Saltar y jugar ya? Y / Intro / Círculo: sí   N / Cuadrado / Esc: seguir preparando (puede haber tirones hasta que acabe)", "Skip and play now? Y / Enter / Circle: yes   N / Square / Esc: keep preparing (may stutter until it ends)", "Saltar e jogar já? Y / Enter / Círculo: sim   N / Quadrado / Esc: continuar (pode haver engasgos até acabar)", "Passer et jouer ? Y / Entrée / Rond : oui   N / Carré / Échap : continuer (saccades possibles jusqu'à la fin)", "Saltare e giocare? Y / Invio / Cerchio: sì   N / Quadrato / Esc: continua (possibili scatti fino alla fine)", "Überspringen und spielen? Y / Enter / Kreis: ja   N / Quadrat / Esc: weiter (Ruckler bis zum Ende möglich)"}},
	{{"archivo de solo lectura", "read-only file", "ficheiro só de leitura", "fichier en lecture seule", "file di sola lettura", "schreibgeschützte Datei"}},
	{{"no se pudo escribir (¿solo lectura o sin permiso?)", "could not write (read-only or no permission?)", "não foi possível escrever (só de leitura ou sem permissão?)", "écriture impossible (lecture seule ou pas de droit ?)", "impossibile scrivere (sola lettura o senza permesso?)", "Schreiben fehlgeschlagen (schreibgeschützt oder keine Rechte?)"}},
	{{"la carpeta del juego no es válida (o es un .zar)", "the game folder is not valid (or is a .zar)", "a pasta do jogo não é válida (ou é um .zar)", "le dossier du jeu n'est pas valide (ou c'est un .zar)", "la cartella del gioco non è valida (o è un .zar)", "der Spielordner ist ungültig (oder eine .zar)"}},
	{{"no se pudo borrar", "could not delete", "não foi possível apagar", "suppression impossible", "impossibile eliminare", "Löschen fehlgeschlagen"}},
	{{"Hasta dónde se ven en alta calidad los modelos lejanos. Más alto: más detalle a lo lejos.", "How far distant models stay high quality. Higher: more detail far away.", "Até onde os modelos distantes ficam em alta qualidade. Mais alto: mais detalhe ao longe.", "Jusqu'où les modèles lointains restent en haute qualité. Plus haut : plus de détail au loin.", "Fin dove i modelli lontani restano in alta qualità. Più alto: più dettaglio in lontananza.", "Wie weit ferne Modelle in hoher Qualität bleiben. Höher: mehr Detail in der Ferne."}},
	{{"Radio alrededor de la cámara en el que se dibujan objetos. Más alto: más objetos, más CPU.", "Radius around the camera where objects are drawn. Higher: more objects, more CPU.", "Raio à volta da câmara onde se desenham objetos. Mais alto: mais objetos, mais CPU.", "Rayon autour de la caméra où les objets sont dessinés. Plus haut : plus d'objets, plus de CPU.", "Raggio attorno alla camera in cui si disegnano oggetti. Più alto: più oggetti, più CPU.", "Radius um die Kamera, in dem Objekte gezeichnet werden. Höher: mehr Objekte, mehr CPU."}},
	{{"Distancia máxima de los objetos cercanos. Más baja: más FPS si el procesador va justo.", "Max distance of nearby objects. Lower: more FPS when the CPU is the limit.", "Distância máxima dos objetos próximos. Mais baixa: mais FPS se o processador vai à justa.", "Distance max des objets proches. Plus basse : plus de FPS si le processeur est juste.", "Distanza massima degli oggetti vicini. Più bassa: più FPS se il processore è al limite.", "Maximale Distanz naher Objekte. Niedriger: mehr FPS, wenn die CPU limitiert."}},
	{{"Distancia máxima de los objetos lejanos. Más baja: menos objetos a lo lejos, más FPS.", "Max distance of far objects. Lower: fewer objects far away, more FPS.", "Distância máxima dos objetos longe. Mais baixa: menos objetos ao longe, mais FPS.", "Distance max des objets lointains. Plus basse : moins d'objets au loin, plus de FPS.", "Distanza massima degli oggetti lontani. Più bassa: meno oggetti lontani, più FPS.", "Maximale Distanz ferner Objekte. Niedriger: weniger Objekte in der Ferne, mehr FPS."}},
	{{"Memoria para cargar modelos detallados. Más: menos cambios de detalle a la vista, más RAM.", "Memory to stream detailed models. More: fewer visible detail swaps, more RAM.", "Memória para carregar modelos detalhados. Mais: menos trocas de detalhe visíveis, mais RAM.", "Mémoire pour charger les modèles détaillés. Plus : moins de changements visibles, plus de RAM.", "Memoria per caricare modelli dettagliati. Più: meno cambi di dettaglio visibili, più RAM.", "Speicher für detaillierte Modelle. Mehr: weniger sichtbare Detailwechsel, mehr RAM."}},
	{{"Cuánto detalle de los modelos se carga. Más alto: más nítido de cerca, más memoria.", "How much model detail is loaded. Higher: sharper up close, more memory.", "Quanto detalhe dos modelos se carrega. Mais alto: mais nítido de perto, mais memória.", "Quantité de détail des modèles chargée. Plus haut : plus net de près, plus de mémoire.", "Quanto dettaglio dei modelli si carica. Più alto: più nitido da vicino, più memoria.", "Wie viel Modelldetail geladen wird. Höher: schärfer aus der Nähe, mehr Speicher."}},
	{{"Distancia a la que los objetos pequeños se desvanecen. Más alto: aparecen menos de golpe.", "Distance at which small objects fade. Higher: less pop-in.", "Distância a que os objetos pequenos desaparecem. Mais alto: menos aparecem de repente.", "Distance de fondu des petits objets. Plus haut : moins d'apparitions soudaines.", "Distanza a cui svaniscono gli oggetti piccoli. Più alto: meno comparse improvvise.", "Distanz, ab der kleine Objekte ausblenden. Höher: weniger Aufploppen."}},
	{{"Distancia a la que los personajes lejanos se desvanecen. Más alto: se ven más lejos.", "Distance at which far characters fade. Higher: seen farther away.", "Distância a que as personagens longe desaparecem. Mais alto: veem-se mais longe.", "Distance de fondu des personnages lointains. Plus haut : visibles plus loin.", "Distanza a cui svaniscono i personaggi lontani. Più alto: si vedono più lontano.", "Distanz, ab der ferne Figuren ausblenden. Höher: weiter sichtbar."}},
	{{"Sombras finas de las luces cercanas. Más bajo: menos alcance, más FPS en la GPU.", "Fine shadows of nearby lights. Lower: shorter range, more GPU FPS.", "Sombras finas das luzes próximas. Mais baixo: menos alcance, mais FPS na GPU.", "Ombres fines des lumières proches. Plus bas : moins de portée, plus de FPS GPU.", "Ombre sottili delle luci vicine. Più basso: meno portata, più FPS sulla GPU.", "Feine Schatten naher Lichter. Niedriger: weniger Reichweite, mehr GPU-FPS."}},
	{{"Cuántos objetos rompibles proyectan sombra a la vez. Más bajo: más FPS en peleas.", "How many breakable objects cast shadows at once. Lower: more FPS in fights.", "Quantos objetos destrutíveis fazem sombra ao mesmo tempo. Mais baixo: mais FPS em lutas.", "Nombre d'objets destructibles qui projettent une ombre. Plus bas : plus de FPS en combat.", "Quanti oggetti distruttibili fanno ombra insieme. Più basso: più FPS nei combattimenti.", "Wie viele zerstörbare Objekte gleichzeitig Schatten werfen. Niedriger: mehr FPS im Kampf."}},
	{{"Hasta dónde entran los objetos en el ray tracing del juego. Más alto: más reflejos, más GPU.", "How far objects enter the game's ray tracing. Higher: more reflections, more GPU.", "Até onde os objetos entram no ray tracing do jogo. Mais alto: mais reflexos, mais GPU.", "Portée des objets dans le ray tracing du jeu. Plus haut : plus de reflets, plus de GPU.", "Fin dove gli oggetti entrano nel ray tracing del gioco. Più alto: più riflessi, più GPU.", "Wie weit Objekte ins Raytracing des Spiels kommen. Höher: mehr Spiegelungen, mehr GPU."}},
	{{"Cuántas superficies y cuánta distancia traza el RT del juego. Más bajo: menos coste de RT, más FPS.", "How many surfaces and how far the game's RT traces. Lower: less RT cost, more FPS.", "Quantas superfícies e que distância o RT do jogo traça. Mais baixo: menos custo de RT, mais FPS.", "Surfaces et distance tracées par le RT du jeu. Plus bas : RT moins coûteux, plus de FPS.", "Quante superfici e quanta distanza traccia il RT del gioco. Più basso: meno costo RT, più FPS.", "Wie viele Flächen und wie weit das RT des Spiels verfolgt. Niedriger: weniger RT-Kosten, mehr FPS."}},
	{{"Hasta dónde entra el escenario en el ray tracing del juego. Más alto: más detalle, más GPU.", "How far scenery enters the game's ray tracing. Higher: more detail, more GPU.", "Até onde o cenário entra no ray tracing do jogo. Mais alto: mais detalhe, mais GPU.", "Portée du décor dans le ray tracing du jeu. Plus haut : plus de détail, plus de GPU.", "Fin dove lo scenario entra nel ray tracing del gioco. Più alto: più dettaglio, più GPU.", "Wie weit die Umgebung ins Raytracing des Spiels kommt. Höher: mehr Detail, mehr GPU."}},
	// The profiler (F10)
	{{"Perfilador (F10)", "Profiler (F10)", "Perfilador (F10)", "Profileur (F10)", "Profiler (F10)", "Profiler (F10)"}},
	{{"PERFILADOR (F10)", "PROFILER (F10)", "PERFILADOR (F10)", "PROFILEUR (F10)", "PROFILER (F10)", "PROFILER (F10)"}},
	{{"Muestra u oculta el perfilador: ms por fotograma del juego, del hilo GPU (y sus fases), del rec-thread y de la GPU, esperas, RAM y una gráfica.", "Shows or hides the profiler: ms per frame of the game, the GPU thread (and its phases), the rec-thread and the GPU, waits, RAM and a graph.", "Mostra ou oculta o perfilador: ms por fotograma do jogo, do fio GPU (e fases), do rec-thread e da GPU, esperas, RAM e um gráfico.", "Affiche ou masque le profileur : ms par image du jeu, du thread GPU (et ses phases), du rec-thread et du GPU, attentes, RAM et un graphique.", "Mostra o nasconde il profiler: ms per fotogramma del gioco, del thread GPU (e fasi), del rec-thread e della GPU, attese, RAM e un grafico.", "Zeigt oder verbirgt den Profiler: ms pro Bild von Spiel, GPU-Thread (mit Phasen), Rec-Thread und GPU, Wartezeiten, RAM und ein Diagramm."}},
	{{"Hilo GPU", "GPU thread", "Fio GPU", "Thread GPU", "Thread GPU", "GPU-Thread"}},
	{{"Esperas", "Waits", "Esperas", "Attentes", "Attese", "Wartezeiten"}},
	{{"Trabajo", "Work", "Trabalho", "Travail", "Lavoro", "Arbeit"}},
	{{"Fallos pag.", "Page faults", "Falhas pág.", "Défauts pg.", "Page fault", "Seitenfehler"}},
	{{"sin fotogramas", "no frames", "sem fotogramas", "aucune image", "nessun fotogramma", "keine Bilder"}},
	// The metrics panel (F8)
	{{"Métricas (F8)", "Metrics (F8)", "Métricas (F8)", "Statistiques (F8)", "Metriche (F8)", "Messwerte (F8)"}},
	{{"Muestra u oculta el panel de métricas: FPS, frametime, CPU, GPU, RAM, VRAM y resolución.", "Shows or hides the metrics panel: FPS, frametime, CPU, GPU, RAM, VRAM and resolution.", "Mostra ou oculta o painel de métricas: FPS, frametime, CPU, GPU, RAM, VRAM e resolução.", "Affiche ou masque le panneau de statistiques : FPS, frametime, CPU, GPU, RAM, VRAM et résolution.", "Mostra o nasconde il pannello delle metriche: FPS, frametime, CPU, GPU, RAM, VRAM e risoluzione.", "Zeigt oder verbirgt die Messwerte: FPS, Frametime, CPU, GPU, RAM, VRAM und Auflösung."}},
	{{"GPU reloj", "GPU clock", "GPU clock", "GPU fréq.", "GPU clock", "GPU-Takt"}},
	{{"CPU reloj", "CPU clock", "CPU clock", "CPU fréq.", "CPU clock", "CPU-Takt"}},
	{{"Escala", "Scaling", "Escala", "Échelle", "Scala", "Skalierung"}},
	{{"Resol.", "Res.", "Resol.", "Résol.", "Risol.", "Aufl."}},
	{{"Modelo", "Model", "Modelo", "Modèle", "Modello", "Modell"}},
	{{"FG ahora", "FG now", "FG agora", "FG actuel", "FG ora", "FG jetzt"}},
	{{"1 % bajo", "1 % low", "1 % baixo", "1 % bas", "1 % minimo", "1 % Tief"}},
	{{"(sin nvidia-smi)", "(no nvidia-smi)", "(sem nvidia-smi)", "(pas de nvidia-smi)", "(senza nvidia-smi)", "(kein nvidia-smi)"}},
	{{"Apagada (menú F1)", "Off (F1 menu)", "Desligada (menu F1)", "Coupée (menu F1)", "Spenta (menu F1)", "Aus (F1-Menü)"}},
	{{"FPS %.0f  (real %.0f)", "FPS %.0f  (real %.0f)", "FPS %.0f  (real %.0f)", "FPS %.0f  (réel %.0f)", "FPS %.0f  (reali %.0f)", "FPS %.0f  (echt %.0f)"}},
	{{"Cargando...", "Loading...", "A carregar...", "Chargement...", "Caricamento...", "Lädt..."}},
	{{"frametime (ms)  40   verde media, naranja picos", "frametime (ms)  40   green mean, orange peaks", "frametime (ms)  40   verde média, laranja picos", "frametime (ms)  40   vert moyenne, orange pics", "frametime (ms)  40   verde media, arancione picchi", "Frametime (ms)  40   grün Mittel, orange Spitzen"}},
};
// clang-format on

const std::unordered_map<std::string, const Row*>& Table() {
	static const std::unordered_map<std::string, const Row*> table = [] {
		std::unordered_map<std::string, const Row*> t;
		for (const auto& r: kRows) t.emplace(r.text[0], &r);
		return t;
	}();
	return table;
}

} // namespace

void SetLanguage(const std::string& id) {
	g_lang = 0;
	for (int i = 0; i < kMenuLanguageCount; i++)
		if (id == kMenuLanguages[i]) g_lang = i;
}

const char* Language() {
	return kMenuLanguages[g_lang];
}

const char* T(const char* es) {
	if (g_lang == 0 || es == nullptr) return es;
	const auto& t  = Table();
	const auto  it = t.find(es);
	return it != t.end() ? it->second->text[g_lang] : es;
}

std::string DetectWindowsLanguage() {
#if defined(_WIN32)
	switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
		case LANG_SPANISH: return "es";
		case LANG_PORTUGUESE: return "pt";
		case LANG_FRENCH: return "fr";
		case LANG_ITALIAN: return "it";
		case LANG_GERMAN: return "de";
		default: return "en";
	}
#else
	return "es";
#endif
}

} // namespace Port::I18n
