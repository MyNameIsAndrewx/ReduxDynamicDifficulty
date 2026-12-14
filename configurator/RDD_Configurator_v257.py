from PySide6.QtCore import Qt, QSize, QProcess
from PySide6.QtGui import QColor, QPainter, QPen, QFont
from PySide6.QtWidgets import (
    QApplication, QMainWindow, QWidget, QFileDialog, QMessageBox, QLabel,
    QPushButton, QVBoxLayout, QHBoxLayout, QFrame, QStackedWidget, QLineEdit,
    QCheckBox, QComboBox, QTextEdit, QGridLayout, QScrollArea, QSlider,
    QTableWidget, QTableWidgetItem, QSizePolicy, QHeaderView
)
from pathlib import Path
import configparser, shutil, datetime, json, os, tempfile, subprocess, math, sys

ROOT = Path(os.environ.get("LOCALAPPDATA") or (Path.home() / ".local" / "share")) / "ReduxDynamicDifficulty"
PREFS = ROOT / "preferences.json"
APP_DIR = Path(sys.executable if getattr(sys, "frozen", False) else __file__).resolve().parent

from rdd_runtime import Runtime, MODES as POLICE_MODES

POLICE_CATALOG = APP_DIR / "profiles/police/catalog.json"

def runtime():
    return Runtime(POLICE_CATALOG.parent, ROOT / "backups")

def police_catalog():
    return runtime().catalog["profiles"]

def police_state(game):
    if game is None:
        raise ValueError("Select a game folder first")
    return runtime().state(game)

def load_preferences():
    try:
        data = json.loads(PREFS.read_text(encoding="utf-8"))
        return data if isinstance(data, dict) else {}
    except (OSError, ValueError):
        return {}

def save_preferences(**updates):
    data = load_preferences()
    data.update(updates)
    ROOT.mkdir(parents=True, exist_ok=True)
    temp = None
    try:
        with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", dir=ROOT, delete=False) as f:
            temp = Path(f.name)
            json.dump(data, f, ensure_ascii=False, indent=2)
        os.replace(temp, PREFS)
    finally:
        if temp is not None:
            temp.unlink(missing_ok=True)

LANGUAGE = load_preferences().get("language", "en")
TRANSLATIONS = {'General': 'General', 'Races': 'Carreras', 'Police': 'Policía', 'Time Trials': 'Contrarreloj', 'Traffic': 'Tráfico', 'Advanced': 'Avanzado', 'Profiles': 'Perfiles', 'Diagnostics': 'Diagnóstico', 'OVERVIEW': 'GENERAL', 'GAMEPLAY': 'JUGABILIDAD', 'SYSTEM': 'SISTEMA', 'Profile': 'Perfil', 'Original': 'Original', 'Easy': 'Fácil', 'Normal': 'Normal', 'Hard': 'Difícil', 'Nightmare': 'Pesadilla', 'Impossible': 'Imposible', 'Custom': 'Personalizado', 'Disabled': 'Desactivado', 'Very Low': 'Muy bajo', 'Low': 'Bajo', 'Medium': 'Medio', 'High': 'Alto', 'Maximum': 'Máximo', 'Minimal': 'Mínimo', 'Standard': 'Estándar', 'Debug': 'Depuración', 'Ready': 'Listo', 'Game folder…': 'Carpeta del juego…', 'Loaded existing configuration': 'Configuración cargada', 'Reload': 'Recargar', 'Save configuration': 'Guardar configuración', 'Unsaved changes': 'Cambios sin guardar', 'Discard unsaved changes?': '¿Descartar los cambios sin guardar?', 'Select game folder': 'Seleccionar carpeta del juego', 'Quick difficulty setup': 'Ajuste rápido de dificultad', 'Apply a shared difficulty to races, police and time trials. Traffic remains independent.': 'Aplica una dificultad común a carreras, policía y contrarreloj. El tráfico es independiente.', 'Apply to all': 'Aplicar a todos', 'Core settings': 'Configuración principal', 'Exact in-game profile name': 'Nombre exacto del perfil en el juego', 'Enable RDD': 'Activar RDD', 'Preview only (no gameplay changes)': 'Solo vista previa (sin cambios en el juego)', 'Load recommended defaults': 'Cargar ajustes recomendados', 'Open scripts folder': 'Abrir carpeta scripts', 'Configure the authorized career profile and core status of the mod.': 'Configura el perfil autorizado de campaña y el estado del mod.', 'Selected difficulty': 'Dificultad seleccionada', 'Native game behavior for this module.': 'Comportamiento original del juego en este módulo.', 'Gentler difficulty progression.': 'Progresión de dificultad más suave.', 'Balanced progressive challenge.': 'Desafío progresivo equilibrado.', 'More demanding campaign progression.': 'Progresión de campaña más exigente.', 'Very demanding progression.': 'Progresión muy exigente.', 'Extreme challenge.': 'Desafío extremo.', 'Uses your own multiplier curves.': 'Utiliza tus propias curvas de multiplicadores.', 'How to read this graph': 'Cómo interpretar este gráfico', 'These are requested engine multipliers across the Blacklist. They show progression from Sonny (#15) to Razor (#1).': 'Multiplicadores solicitados al motor a lo largo de la Blacklist, desde Sonny (#15) hasta Razor (#1).', 'Drive speed': 'Velocidad de conducción', 'Driver skill': 'Habilidad de los rivales', 'Shortcut selection': 'Selección de atajos', 'Velocity balance': 'Balance de velocidad', 'Career performance': 'Rendimiento en campaña', 'Top speed': 'Velocidad máxima', 'Adaptive driving': 'Conducción adaptativa', 'Adaptive stability': 'Estabilidad adaptativa', 'Career difficulty progression for rival performance and adaptive driving.': 'Progresión del rendimiento de rivales y conducción adaptativa en campaña.', 'Races progression': 'Progresión de carreras', 'Police performance': 'Rendimiento policial', 'Police fleet limits': 'Límites de flota policial', 'Police adjustments are reserved for a future update. Native behavior is preserved.': 'Los ajustes policiales se reservan para una futura actualización. Se conserva el comportamiento nativo.', 'Police progression': 'Progresión policial', 'Automatic time adjustments': 'Ajuste automático de tiempo', 'Time budget progression for Tollbooth events and similar time-based challenges.': 'Progresión del tiempo disponible en eventos de peaje y similares.', 'Time Trial progression': 'Progresión de contrarreloj', 'Independent traffic preference. It no longer scales with campaign progression.': 'Preferencia de tráfico independiente de la progresión de campaña.', 'Traffic preference': 'Preferencia de tráfico', 'Traffic density: Original': 'Densidad de tráfico: Original', 'Traffic density: ': 'Densidad de tráfico: ', 'Apply selected traffic density': 'Aplicar densidad seleccionada', 'Explanation': 'Explicación', 'Original keeps the native event value.': 'Original conserva el valor nativo del evento.', 'Disabled forces 0% traffic in normal traffic-enabled events.': 'Desactivado establece 0% en eventos que permiten tráfico.', 'Custom lets you choose any value from 0% to 100%.': 'Personalizado permite elegir un valor de 0% a 100%.', 'Custom curves and experimental systems. Custom values are only used when a module is set to Custom.': 'Curvas personalizadas y sistemas experimentales. Los valores solo se usan en modo Personalizado.', 'Custom curves': 'Curvas personalizadas', 'Field': 'Campo', 'Acceleration': 'Aceleración', 'TopSpeed': 'Velocidad máxima', 'PoliceIndex': 'Índice policial', 'TimeLimit': 'Tiempo disponible', 'Police index': 'Índice policial', 'Time budget': 'Tiempo disponible', 'Driving analytics': 'Análisis de conducción', 'Nitrous analytics': 'Análisis de nitro', 'PID sampling': 'Muestreo PID', 'Recovery analytics': 'Análisis de recuperación', 'Temporal detection': 'Detección temporal', 'Experimental reverse assistance': 'Asistencia experimental de reversa', 'Experimental direct NOS hook': 'Hook directo de nitro experimental', 'Export and import configuration presets as JSON.': 'Exporta e importa configuraciones predefinidas en JSON.', 'Preset management': 'Gestión de configuraciones', 'Export preset JSON': 'Exportar JSON', 'Import preset JSON': 'Importar JSON', 'Notes': 'Notas', 'Importing a preset only updates the UI.': 'Importar solo actualiza la interfaz.', 'Use Save configuration to write the changes to the INI files.': 'Usa Guardar configuración para escribir los cambios en los INI.', 'Your savegame is not modified by this tool.': 'Esta herramienta no modifica tus partidas guardadas.', 'Preview the latest log and export it when needed.': 'Consulta el registro reciente y expórtalo cuando sea necesario.', 'Diagnostics configuration': 'Configuración de diagnóstico', 'Minimal: 10 seconds | Standard: 3 seconds | Debug: 1 second': 'Mínimo: 10 s | Estándar: 3 s | Depuración: 1 s', 'Latest log preview': 'Vista previa del registro', 'Refresh log preview': 'Actualizar registro', 'Export full log': 'Exportar registro completo', 'Defaults': 'Valores recomendados', 'Load recommended Normal settings?': '¿Cargar los ajustes recomendados de dificultad Normal?', 'Saved — restart game': 'Guardado — reinicia el juego', 'Saved': 'Guardado', 'Save failed': 'Error al guardar', 'Export preset': 'Exportar configuración', 'Export failed': 'Error al exportar', 'Import preset': 'Importar configuración', 'Preset loaded — unsaved': 'Configuración importada — sin guardar', 'Import failed': 'Error al importar', 'No log available. Launch the game to generate one.': 'No hay registro disponible. Inicia el juego para generarlo.', 'Export log': 'Exportar registro', 'Configuration unavailable': 'Configuración no disponible', 'Load failed': 'Error al cargar', 'Exit': 'Salir', 'Requested multipliers | 100% = native reference': 'Multiplicadores solicitados | 100% = referencia original', 'Unified Configuration 1.0.1': 'Configurador unificado 1.0.1', 'Application preferences': 'Preferencias de la aplicación', 'Language (restart required)': 'Idioma (requiere reiniciar)', 'Language saved': 'Idioma guardado', 'Close and reopen the configurator to apply the language.': 'Cierra y vuelve a abrir el configurador para aplicar el idioma.', 'Select a valid game folder containing speed.exe and the five RDD INI files.': 'Selecciona una carpeta válida con speed.exe y los cinco INI de RDD.', 'Preferences failed': 'Error de preferencias', 'Configuration saved.': 'Configuración guardada.', 'Restart the game.': 'Reinicia el juego.', 'Backup:': 'Copia de seguridad:', 'Load a valid configuration first': 'Carga primero una configuración válida', 'Close speed.exe before saving.': 'Cierra speed.exe antes de guardar.'}

TRANSLATIONS.update({"Invalid profile name": "Nombre de perfil inválido", "Enter a profile name before enabling RDD.": "Introduce un nombre de perfil antes de activar RDD."})

TRANSLATIONS.update({
    "Proportional time scaling": "Escalado proporcional del tiempo"
})

TRANSLATIONS.update({'Unified Configuration | V257': 'Configurador unificado | V257', 'Save and launch': 'Guardar e iniciar', 'V248 native balance | applies on game restart': 'Balance nativo v248 | Se aplica al reiniciar el juego', 'Blacklist rank': 'Puesto en la Blacklist', 'Reference intensity: {value:.2f}%': 'Intensidad de referencia: {value:.2f}%', 'V248 | Reference intensity (%)': 'V248 | Intensidad de referencia (%)', '100% = capped Redux-Old reference': '100% = referencia limitada del Redux antiguo', 'Catalog unavailable': 'Catálogo no disponible', 'Important': 'Importante', 'Static VLT patch affects the whole game, not only the authorized save. Use the matching career. Original removes the RDD patch. Progression updates between sessions. Custom police curves are not supported.': 'El parche VLT afecta a todo el juego, no solo a la partida autorizada. Usa la carrera correspondiente. Original retira el parche RDD. La progresión se actualiza entre sesiones. No se admiten curvas policiales personalizadas.', 'Saved profile: {mode} · #{rank}': 'Perfil guardado: {mode} · #{rank}', 'Pending police selection': 'Selección policial pendiente de guardar', 'Police selection saved': 'Selección policial guardada', 'Saved profile unavailable': 'Perfil guardado no disponible', 'Session closed | profile reloaded': 'Sesión cerrada | Perfil recargado', 'Launcher failed': 'Error al iniciar el juego', 'Close the game before closing the configurator.': 'Cierra el juego antes de cerrar el configurador.', 'Select Police Original before disabling RDD or enabling Preview Only.': 'Selecciona Policía Original antes de desactivar RDD o activar Solo vista previa.', 'Close speed.exe before saving.': 'Cierra el juego antes de guardar.', 'Custom police mode is not supported': 'El modo policial personalizado no está disponible', 'Load a valid configuration first': 'Carga primero una configuración válida'})

BLACKLIST_NAMES = ("", "Razor", "Bull", "Ronnie", "JV", "Webster", "Ming", "Kaze", "Jewels", "Earl", "Baron", "Big Lou", "Izzy", "Vic", "Taz", "Sonny")
POLICE_COLORS = {"Original":"#9ca3af", "Easy":"#6ee7b7", "Normal":"#7cb6ff", "Hard":"#f5c35d", "Nightmare":"#fb9568", "Impossible":"#f87171"}

def tr(text):
    return TRANSLATIONS.get(text, text) if LANGUAGE == "es" else text

class InternalCombo(QComboBox):
    # The visible label is translated; the data is the stable engine identifier.
    def addItems(self, values):
        for value in values:
            self.addItem(tr(value), value)

    def currentText(self):
        return self.currentData() or ""

    def setCurrentText(self, value):
        index = self.findData(value)
        if index >= 0:
            self.setCurrentIndex(index)

def initial_game():
    saved = load_preferences().get("game")
    candidates = [APP_DIR.parent, APP_DIR]
    if saved:
        candidates.append(Path(saved))
    for path in candidates:
        if valid_game(path):
            return path.resolve()
    return None

def valid_game(path):
    return path is not None and (path / "speed.exe").is_file() and all((path / "scripts" / name).is_file() for name in FILES.values())

FILES = {
    "main": "ReduxDynamicDifficulty.ini",
    "performance": "RDD_Performance_v09.ini",
    "police": "RDD_Police_v10.ini",
    "time": "RDD_TimeTrial_v11.ini",
    "traffic": "RDD_Traffic_v12.ini",
}
MODES = ("Original","Easy","Normal","Hard","Nightmare","Impossible","Custom")
RANKS = (15,12,9,6,3,1)
FIELDS = ("Acceleration","TopSpeed","PoliceIndex","TimeLimit")
BOUNDS = ((50,400),(70,260),(50,250),(65,150))

CURVES = {'Original': [[100, 100, 100, 100, 100, 100], [100, 100, 100, 100, 100, 100], [100, 100, 100, 100, 100, 100], [100, 100, 100, 100, 100, 100]], 'Easy': [[95.0, 100.0, 105.0, 110.0, 115.0, 120.0], [95.0, 98.0, 100.0, 102.0, 104.0, 106.0], [50.0, 60.0, 70.0, 80.0, 90.0, 100.0], [125.0, 120.0, 115.0, 110.0, 108.0, 105.0]], 'Normal': [[110.0, 125.0, 140.0, 155.0, 170.0, 185.0], [102.0, 105.0, 109.0, 113.0, 117.0, 120.0], [55.0, 70.0, 85.0, 105.0, 125.0, 140.0], [110.0, 108.0, 105.0, 103.0, 101.0, 100.0]], 'Hard': [[120.0, 140.0, 157.5, 175.0, 192.5, 210.0], [103.5, 108.5, 113.5, 118.5, 123.5, 127.5], [65.0, 85.0, 110.0, 135.0, 160.0, 180.0], [98, 95, 92, 89.5, 87, 85]], 'Nightmare': [[130.0, 155.0, 175.0, 195.0, 215.0, 235.0], [105.0, 112.0, 118.0, 124.0, 130.0, 135.0], [75.0, 100.0, 130.0, 160.0, 195.0, 225.0], [92.5, 88, 85, 82.25, 79.5, 77]], 'Impossible': [[155.0, 185.0, 210.0, 235.0, 260.0, 285.0], [115.0, 125.0, 135.0, 145.0, 155.0, 165.0], [95.0, 125.0, 160.0, 190.0, 225.0, 250.0], [87, 81, 78, 75, 72, 69]]}

FLAGS = (
    ("performance","DriveSpeed","EnableAutomatic",1,"Drive speed"),
    ("performance","Skill","EnableAutomatic",1,"Driver skill"),
    ("performance","ShortcutChance","EnableAutomatic",1,"Shortcut selection"),
    ("performance","AdaptiveDriving","VelocityBalance",1,"Velocity balance"),
    ("performance","DrivingAnalytics","Enabled",1,"Driving analytics"),
    ("main","General","Enabled",1,"Enable RDD"),
    ("main","General","PreviewOnly",0,"Preview only (no gameplay changes)"),
    ("performance","Career","EnableAutomatic",1,"Career performance"),
    ("performance","Speed","EnableAutomatic",1,"Top speed"),
    ("performance","AdaptiveDriving","Enabled",1,"Adaptive driving"),
    ("performance","AdaptiveDriving","Stability",1,"Adaptive stability"),
    ("police","Police","EnablePerformance",0,"Police performance"),
    ("police","Police","EnableFleet",0,"Police fleet limits"),
    ("time","TimeTrials","EnableAutomatic",1,"Automatic time adjustments"),
    ("time","TimeTrials","EnableProportional",1,"Proportional time scaling"),
    ("traffic","Traffic","EnableAutomatic",1,"Apply selected traffic density"),
    ("performance","NitrousAnalytics","Enabled",1,"Nitrous analytics"),
    ("performance","NitrousAnalytics","PidSampling",1,"PID sampling"),
    ("performance","RecoveryAnalytics","Enabled",1,"Recovery analytics"),
    ("performance","RecoveryAnalytics","TemporalDetection",1,"Temporal detection"),
    ("performance","RecoveryAnalytics","Assistance",0,"Experimental reverse assistance"),
    ("performance","NitrousAnalytics","DirectHook",0,"Experimental direct NOS hook"),
)

COLORS = {
    "bg": "#10141a",
    "panel": "#161c24",
    "panel2": "#1d2530",
    "panel3": "#252f3b",
    "text": "#edf2f7",
    "muted": "#9eabb8",
    "accent": "#f2b84b",
    "accent2": "#78b5ff",
    "accent3": "#67d39b",
    "danger": "#ff6b6b",
    "border": "#2f3a46",
}

def parser():
    c = configparser.ConfigParser(interpolation=None, strict=True)
    c.optionxform = str
    return c

def read_configs(game):
    out = {}
    for k, name in FILES.items():
        p = game / "scripts" / name
        if not p.is_file():
            raise FileNotFoundError(p)
        c = parser()
        c.read_string(p.read_text(encoding="utf-8-sig"))
        out[k] = c
    return out

def setval(c, sec, key, val):
    if not c.has_section(sec):
        c.add_section(sec)
    c.set(sec, key, str(val))

def running():
    if os.name != "nt":
        return False
    p = subprocess.run(
        ["tasklist","/FI","IMAGENAME eq speed.exe","/FO","CSV","/NH"],
        capture_output=True, text=True, check=True,
        creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)
    )
    return '"speed.exe"' in p.stdout.lower()

def save_configs(game, configs):
    # Release 1.0: keep experimental police features disabled.
    configs["main"]["Police"]["Mode"] = "Original"
    configs["police"]["Police"]["EnablePerformance"] = "0"
    configs["police"]["Police"]["EnableFleet"] = "0"
    configs["performance"]["RecoveryAnalytics"]["Assistance"] = "0"
    configs["performance"]["NitrousAnalytics"]["DirectHook"] = "0"

    if not configs["performance"].has_section("TrafficAvoidance"):
        configs["performance"].add_section("TrafficAvoidance")

    for key, value in {
        "Enabled": "0",
        "ObserverOnly": "1",
        "EnableRadius": "0",
        "EnableLookAhead": "0",
        "CollisionAnalytics": "0"
    }.items():
        configs["performance"]["TrafficAvoidance"][key] = value

    if running():
        raise RuntimeError(tr("Close speed.exe before saving."))
    backup = ROOT / "backups" / ("GUI_V1_FINAL_" + datetime.datetime.now().strftime("%Y%m%d-%H%M%S-%f"))
    backup.mkdir(parents=True, exist_ok=True)
    staged = []
    try:
        for k, name in FILES.items():
            p = game / "scripts" / name
            shutil.copy2(p, backup / name)
            with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", dir=p.parent, delete=False, newline="\n") as f:
                staged.append((Path(f.name), p))
                configs[k].write(f, space_around_delimiters=False)
        if running():
            raise RuntimeError(tr("Close speed.exe before saving."))
        changed = []
        try:
            for temp, p in staged:
                os.replace(temp, p)
                changed.append(p)
        except Exception:
            for p in changed:
                shutil.copy2(backup / p.name, p)
            raise
    finally:
        for temp, _ in staged:
            temp.unlink(missing_ok=True)
    return backup

def safe_float(text, default=0.0):
    try:
        return float(text)
    except Exception:
        return default

def safe_int(text, default=0):
    try:
        return int(text)
    except Exception:
        return default


def validate_preset(d):

    if not isinstance(d, dict):
        raise ValueError("Invalid preset document")

    profile = d.get("profile")

    if not isinstance(profile, str):
        raise ValueError("Invalid profile")

    if len(profile.encode("utf-8")) > 32 or any(ord(c) in (0, 10, 13) for c in profile):
        raise ValueError(tr("Invalid profile name"))
    if profile != profile.strip():
        raise ValueError(tr("Invalid profile name"))

    modes = d.get("modes", {})
    if not isinstance(modes, dict):
        raise ValueError("Invalid modes")

    for key in ("Races","Police","TimeTrials"):
        if modes.get(key) not in MODES:
            raise ValueError("Invalid mode: " + key)

    density = d.get("density")

    if type(density) is not int or not -1 <= density <= 100:
        raise ValueError("Invalid traffic density")

    custom = d.get("custom", {})
    if not isinstance(custom, dict):
        raise ValueError("Invalid custom curves")

    for i, field in enumerate(FIELDS):

        lo, hi = BOUNDS[i]

        for rank in RANKS:

            key = f"{field}.{rank}"
            value = custom.get(key)

            if type(value) not in (int, float):
                raise ValueError("Invalid curve: " + key)

            if not math.isfinite(value) or not lo <= value <= hi:
                raise ValueError("Invalid curve: " + key)

    flags = d.get("flags")

    if not isinstance(flags, dict):
        raise ValueError("Invalid flags")

    normalized = dict(d)
    normalized["flags"] = {}

    for k, sec, key, default, label in FLAGS:

        path = f"{k}/{sec}/{key}"
        value = flags.get(path, default)

        if type(value) is not int or value not in (0, 1):
            raise ValueError("Invalid flag: " + path)

        normalized["flags"][path] = value

    if not profile and normalized["flags"]["main/General/Enabled"]:
        raise ValueError(tr("Enter a profile name before enabling RDD."))

    level = d.get("diagnostics", "Standard")

    if level not in ("Minimal","Standard","Debug"):
        raise ValueError("Invalid diagnostic level")

    normalized["modes"] = {k: modes[k] for k in ("Races", "Police", "TimeTrials")}
    normalized["custom"] = {f"{field}.{rank}": custom[f"{field}.{rank}"] for field in FIELDS for rank in RANKS}
    normalized["diagnostics"] = level

    return normalized


class Card(QFrame):
    def __init__(self, title="", body="", accent=None):
        super().__init__()
        self.setObjectName("Card")
        layout = QVBoxLayout(self)
        layout.setContentsMargins(16, 14, 16, 14)
        layout.setSpacing(6)

        self.title = QLabel(tr(title))
        self.title.setObjectName("CardTitle")
        layout.addWidget(self.title)

        self.body = QLabel(tr(body))
        self.body.setWordWrap(True)
        self.body.setObjectName("CardBody")
        layout.addWidget(self.body)

        if accent:
            self.setStyleSheet(self.styleSheet() + f"QFrame#Card{{border-left:4px solid {accent};}}")

class SectionHeader(QWidget):
    def __init__(self, title, subtitle):
        super().__init__()
        lay = QVBoxLayout(self)
        lay.setContentsMargins(0, 0, 0, 0)
        lay.setSpacing(4)

        t = QLabel(tr(title))
        t.setObjectName("HeaderTitle")
        lay.addWidget(t)

        s = QLabel(tr(subtitle))
        s.setWordWrap(True)
        s.setObjectName("HeaderSubtitle")
        lay.addWidget(s)

class NavButton(QPushButton):
    def __init__(self, text):
        super().__init__(text)
        self.setCheckable(True)
        self.setMinimumHeight(42)
        self.setCursor(Qt.PointingHandCursor)
        self.setObjectName("NavButton")

class CurvePreview(QFrame):
    def __init__(self, title, field_indices):
        super().__init__()
        self.setObjectName("ChartFrame")
        self.title = tr(title)
        self.field_indices = field_indices
        self.mode = "Normal"
        self.custom_provider = None
        self.setMinimumHeight(340)

    def set_mode(self, mode):
        self.mode = mode
        self.update()

    def set_custom_provider(self, fn):
        self.custom_provider = fn
        self.update()

    def get_curves(self):
        if self.mode == "Custom" and self.custom_provider:
            return self.custom_provider(self.field_indices)
        return [CURVES[self.mode][i] for i in self.field_indices]


    def paintEvent(self, event):

        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)

        painter.fillRect(
            self.rect(),
            QColor(COLORS["panel2"])
        )

        w = self.width()
        h = self.height()

        if w < 240 or h < 200:
            return

        left = 75
        right = w - 35
        top = 75
        bottom = h - 75

        curves = self.get_curves()
        values = [v for row in curves for v in row]

        maximum = max(150, max(values) * 1.1)
        step = 50 if maximum > 200 else 25
        ymax = math.ceil(maximum / step) * step

        painter.setFont(
            QFont("Segoe UI", 12, QFont.Bold)
        )

        painter.setPen(QColor(COLORS["text"]))
        painter.drawText(20, 27, self.title)

        painter.setFont(QFont("Segoe UI", 9))

        def xpos(rank):
            return left + (15-rank)/14*(right-left)

        def ypos(value):
            return bottom-value/ymax*(bottom-top)

        for value in range(0, int(ymax)+1, step):

            y = int(ypos(value))

            painter.setPen(
                QPen(QColor(COLORS["border"]), 1)
            )

            painter.drawLine(left, y, right, y)

            painter.setPen(
                QColor(COLORS["muted"])
            )

            painter.drawText(
                5, y-10, 60, 20,
                Qt.AlignRight | Qt.AlignVCenter,
                f"{value}%"
            )

        # Native baseline.
        pen = QPen(QColor("#82909d"), 1)
        pen.setStyle(Qt.DashLine)
        painter.setPen(pen)

        y100 = int(ypos(100))
        painter.drawLine(left, y100, right, y100)

        # Blacklist positions.
        for rank in RANKS:

            x = int(xpos(rank))

            painter.setPen(QColor(COLORS["muted"]))

            painter.drawText(
                x-19, bottom+10, 38, 20,
                Qt.AlignCenter,
                f"#{rank}"
            )

        series_colors = [
            COLORS["accent"],
            COLORS["accent2"],
            COLORS["accent3"]
        ]

        legend_names = {
            "Acceleration": "Acceleration",
            "TopSpeed": "Top speed",
            "PoliceIndex": "Police index",
            "TimeLimit": "Time budget"
        }

        for idx, row in enumerate(curves):

            color = QColor(
                series_colors[idx % len(series_colors)]
            )

            field = FIELDS[self.field_indices[idx]]
            name = tr(legend_names[field])

            lx = 22 + idx*175

            painter.setPen(QPen(color, 3))
            painter.drawLine(lx, 50, lx+20, 50)

            painter.setFont(QFont("Segoe UI", 9))
            painter.drawText(lx+28, 54, name)

            pts = [
                (xpos(rank), ypos(value))
                for rank, value in zip(RANKS, row)
            ]

            for a, b in zip(pts, pts[1:]):

                painter.drawLine(
                    int(a[0]), int(a[1]),
                    int(b[0]), int(b[1])
                )

            painter.setBrush(color)

            for x, y in pts:

                painter.drawEllipse(
                    int(x)-4, int(y)-4, 8, 8
                )

        painter.setPen(QColor(COLORS["muted"]))

        painter.setFont(QFont("Segoe UI", 8))

        painter.drawText(
            15, h-27, w-30, 20,
            Qt.AlignCenter,
            tr("Requested multipliers | 100% = native reference")
        )

        painter.end()


class PoliceCurvePreview(QFrame):
    def __init__(self):
        super().__init__()
        self.setObjectName("ChartFrame")
        self.setMinimumHeight(340)
        self.mode = "Original"
        self.rank = 15

    def set_mode(self, mode):
        self.mode = mode
        self.update()

    def paintEvent(self, event):
        p = QPainter(self)
        p.setRenderHint(QPainter.Antialiasing)
        p.fillRect(self.rect(), QColor(COLORS["panel2"]))
        left, right, top, bottom = 60, self.width()-30, 55, self.height()-55
        if right <= left or bottom <= top:
            return
        p.setPen(QColor(COLORS["text"]))
        p.drawText(20, 28, tr("V248 | Reference intensity (%)"))
        for v in (0,25,50,75,100):
            y = int(bottom-(bottom-top)*v/100)
            p.setPen(QColor(COLORS["border"]))
            p.drawLine(left,y,right,y)
            p.setPen(QColor(COLORS["muted"]))
            p.drawText(8,y+4,f"{v}%")
        try:
            values = police_catalog().get(self.mode, {})
            points = [(int(left+(15-r)*(right-left)/14), int(bottom-(bottom-top)*values.get(str(r),0))) for r in range(15,0,-1)]
            p.setPen(QPen(QColor(POLICE_COLORS.get(self.mode, "#9ca3af")),3))
            for a,b in zip(points,points[1:]):
                p.drawLine(*a,*b)
            x,y = points[15-self.rank]
            p.setBrush(QColor(COLORS["accent3"]))
            p.drawEllipse(x-5,y-5,10,10)
        except Exception:
            p.drawText(left,top+25,tr("Catalog unavailable"))
        p.setPen(QColor(COLORS["muted"]))
        for r in RANKS:
            p.drawText(int(left+(15-r)*(right-left)/14)-10,bottom+22,f"#{r}")
        p.drawText(left,self.height()-12,tr("100% = capped Redux-Old reference"))

class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.game = initial_game()
        self.cfg = None
        self.dirty = False
        self.widgets = {}
        self.custom_edits = {}
        self.nav_buttons = {}

        self.setWindowTitle("Redux Dynamic Difficulty | V257")
        self.session_process = None
        self.resize(1360, 860)
        self.setMinimumSize(1120, 720)

        central = QWidget()
        self.setCentralWidget(central)
        root = QVBoxLayout(central)
        root.setContentsMargins(0,0,0,0)
        root.setSpacing(0)

        header = self.build_header()
        root.addWidget(header)

        body = QHBoxLayout()
        body.setContentsMargins(0,0,0,0)
        body.setSpacing(0)
        root.addLayout(body, 1)

        self.page_names = ["General","Races","Police","Time Trials","Traffic","Advanced","Profiles","Diagnostics"]

        self.sidebar = self.build_sidebar()
        body.addWidget(self.sidebar)

        self.stack = QStackedWidget()
        body.addWidget(self.stack, 1)

        self.pages = {}
        for name in self.page_names:
            page = self.build_page_container()
            self.pages[name] = page
            self.stack.addWidget(page)

        self.build_general_page()
        self.build_races_page()
        self.build_police_page()
        self.build_time_page()
        self.build_traffic_page()
        self.build_advanced_page()
        self.build_profiles_page()
        self.build_diagnostics_page()

        footer = self.build_footer()
        root.addWidget(footer)

        self.apply_style()
        self.show_page("General")
        if self.game is not None:
            self.reload(initial=True)
        else:
            self.set_available(False)
            self.footer_label.setText(tr("Select a valid game folder containing speed.exe and the five RDD INI files."))
            self.header_status.setText(tr("Configuration unavailable"))
            self.choose_game()

    def apply_style(self):
        self.setStyleSheet(f"""
        QMainWindow, QWidget {{
            background: {COLORS["bg"]};
            color: {COLORS["text"]};
            font-family: 'Segoe UI';
            font-size: 10pt;
        }}

        QLabel, QCheckBox {{
            background: transparent;
        }}

        QLabel#CardTitle {{
            font-size: 10pt;
        }}

        QLabel#CardBody {{
            font-size: 17pt;
            font-weight: 600;
            color: {COLORS["accent"]};
        }}

        QComboBox {{
            min-height: 28px;
            padding-right: 26px;
        }}

        QComboBox::drop-down {{
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 24px;
            border-left: 1px solid {COLORS["border"]};
        }}

        QComboBox::down-arrow {{
            image: none;
            width: 0;
            height: 0;
            border-left: 5px solid transparent;
            border-right: 5px solid transparent;
            border-top: 6px solid {COLORS["accent"]};
        }}

        QFrame#TopBar {{
            background: #0f141b;
            border-bottom: 1px solid {COLORS["border"]};
        }}
        QLabel#Brand {{
            color: {COLORS["accent"]};
            font-size: 20pt;
            font-weight: 700;
            letter-spacing: 0.5px;
        }}
        QLabel#Tiny {{
            color: {COLORS["muted"]};
            font-size: 9pt;
        }}
        QFrame#SideBar {{
            background: {COLORS["panel"]};
            border-right: 1px solid {COLORS["border"]};
        }}
        QPushButton#NavButton {{
            background: transparent;
            color: {COLORS["text"]};
            text-align: left;
            padding: 10px 14px;
            border: none;
            border-left: 3px solid transparent;
            font-size: 11pt;
        }}
        QPushButton#NavButton:hover {{
            background: {COLORS["panel3"]};
        }}
        QPushButton#NavButton:checked {{
            background: {COLORS["panel3"]};
            border-left: 3px solid {COLORS["accent"]};
            color: {COLORS["accent"]};
            font-weight: 600;
        }}
        QFrame#PageRoot {{
            background: {COLORS["bg"]};
        }}
        QLabel#HeaderTitle {{
            color: {COLORS["accent"]};
            font-size: 24pt;
            font-weight: 700;
        }}
        QLabel#HeaderSubtitle {{
            color: {COLORS["muted"]};
            font-size: 10.5pt;
        }}
        QFrame#Card {{
            background: {COLORS["panel2"]};
            border: 1px solid {COLORS["border"]};
            border-radius: 14px;
        }}
        QLabel#CardTitle {{
            color: {COLORS["text"]};
            font-size: 11pt;
            font-weight: 700;
        }}
        QLabel#CardBody {{
            color: {COLORS["accent"]};
            font-size: 17pt;
            font-weight: 600;
            background: transparent;
        }}
        QFrame#Block {{
            background: {COLORS["panel2"]};
            border: 1px solid {COLORS["border"]};
            border-radius: 14px;
        }}
        QLabel#BlockTitle {{
            color: {COLORS["text"]};
            font-size: 12pt;
            font-weight: 700;
        }}
        QPushButton {{
            background: {COLORS["panel3"]};
            border: 1px solid {COLORS["border"]};
            border-radius: 10px;
            padding: 10px 14px;
            color: {COLORS["text"]};
        }}
        QPushButton:hover {{
            border: 1px solid {COLORS["accent"]};
        }}
        QPushButton#Primary {{
            background: {COLORS["accent"]};
            color: #111;
            font-weight: 700;
            border: none;
        }}
        QPushButton#Primary:hover {{
            background: #f6c96d;
        }}
        QLineEdit, QComboBox, QTextEdit, QTableWidget {{
            background: #121821;
            color: {COLORS["text"]};
            border: 1px solid {COLORS["border"]};
            border-radius: 8px;
            padding: 6px;
        }}
        QComboBox::drop-down {{
            border: none;
        }}
        QScrollArea {{
            border: none;
            background: {COLORS["bg"]};
        }}
        QHeaderView::section {{
            background: {COLORS["panel3"]};
            color: {COLORS["text"]};
            border: none;
            padding: 6px;
        }}
        QCheckBox {{
            spacing: 8px;
        }}
        QSlider::groove:horizontal {{
            height: 6px;
            background: {COLORS["border"]};
            border-radius: 3px;
        }}
        QSlider::handle:horizontal {{
            background: {COLORS["accent"]};
            width: 18px;
            margin: -6px 0;
            border-radius: 9px;
        }}
        QFrame#ChartFrame {{
            background: {COLORS["panel2"]};
            border: 1px solid {COLORS["border"]};
            border-radius: 14px;
        }}
        """)

    def build_header(self):
        frame = QFrame()
        frame.setObjectName("TopBar")
        lay = QHBoxLayout(frame)
        lay.setContentsMargins(20, 16, 20, 16)

        brand_wrap = QVBoxLayout()
        brand = QLabel("REDUX  /  DYNAMIC DIFFICULTY")
        brand.setObjectName("Brand")
        brand_wrap.addWidget(brand)

        tiny = QLabel(tr("Unified Configuration | V257"))
        tiny.setObjectName("Tiny")
        brand_wrap.addWidget(tiny)

        lay.addLayout(brand_wrap)
        lay.addStretch()

        self.header_status = QLabel(tr("Ready"))
        self.header_status.setObjectName("Tiny")
        lay.addWidget(self.header_status)

        language = QComboBox()
        language.addItem("English", "en")
        language.addItem("Español", "es")
        language.setCurrentIndex(1 if LANGUAGE == "es" else 0)
        language.setToolTip(tr("Language (restart required)"))
        language.currentIndexChanged.connect(lambda _: self.change_language(language.currentData()))
        lay.addWidget(language)

        self.game_button = QPushButton(tr("Game folder…"))
        self.game_button.clicked.connect(self.choose_game)
        lay.addWidget(self.game_button)

        return frame

    def change_language(self, value):
        try:
            save_preferences(language=value)
            QMessageBox.information(self, tr("Language saved"), tr("Close and reopen the configurator to apply the language."))
        except OSError as e:
            QMessageBox.warning(self, tr("Preferences failed"), str(e))

    def build_sidebar(self):
        frame = QFrame()
        frame.setObjectName("SideBar")
        frame.setFixedWidth(220)
        lay = QVBoxLayout(frame)
        lay.setContentsMargins(10, 16, 10, 16)
        lay.setSpacing(6)

        groups = {
            "General": "OVERVIEW",
            "Races": "GAMEPLAY",
            "Advanced": "SYSTEM"
        }

        icons = {
            "General": "◈",
            "Races": "⚑",
            "Police": "◇",
            "Time Trials": "◷",
            "Traffic": "▤",
            "Advanced": "≡",
            "Profiles": "▣",
            "Diagnostics": "⌁"
        }

        for name in self.page_names:

            if name in groups:

                category = QLabel(tr(groups[name]))
                category.setObjectName("Tiny")
                category.setContentsMargins(12,12,0,4)
                lay.addWidget(category)

            btn = NavButton(
                icons[name] + "    " + tr(name)
            )
            btn.clicked.connect(lambda checked=False, n=name: self.show_page(n))
            lay.addWidget(btn)
            self.nav_buttons[name] = btn

        lay.addStretch()
        return frame

    def build_page_container(self):
        area = QScrollArea()
        area.setWidgetResizable(True)
        area.setFrameShape(QFrame.NoFrame)

        root = QWidget()
        root.setObjectName("PageRoot")
        lay = QVBoxLayout(root)
        lay.setContentsMargins(24, 24, 24, 24)
        lay.setSpacing(18)

        area.setWidget(root)
        area.root_layout = lay
        area.root_widget = root
        return area

    def build_footer(self):
        frame = QFrame()
        frame.setObjectName("TopBar")
        lay = QHBoxLayout(frame)
        lay.setContentsMargins(18, 12, 18, 12)

        self.footer_label = QLabel(tr("Loaded existing configuration"))
        self.footer_label.setObjectName("Tiny")
        lay.addWidget(self.footer_label)

        lay.addStretch()

        reload_btn = self.reload_btn = QPushButton(tr("Reload"))
        reload_btn.clicked.connect(self.reload)
        lay.addWidget(reload_btn)

        save_btn = self.save_btn = QPushButton(tr("Save configuration"))
        save_btn.setObjectName("Primary")
        save_btn.clicked.connect(self.save)
        lay.addWidget(save_btn)

        self.launch_btn = QPushButton(tr("Save and launch"))
        self.launch_btn.clicked.connect(self.launch_game)
        lay.addWidget(self.launch_btn)
        return frame

    def section_block(self, title):
        frame = QFrame()
        frame.setObjectName("Block")
        lay = QVBoxLayout(frame)
        lay.setContentsMargins(16, 16, 16, 16)
        lay.setSpacing(12)

        lbl = QLabel(tr(title))
        lbl.setObjectName("BlockTitle")
        lay.addWidget(lbl)
        return frame, lay

    def show_page(self, name):
        for n, btn in self.nav_buttons.items():
            btn.setChecked(n == name)
        self.stack.setCurrentWidget(self.pages[name])

    def mark_dirty(self, *_):
        self.dirty = True
        self.footer_label.setText(tr("Unsaved changes"))
        self.header_status.setText(tr("Unsaved changes"))

    def set_available(self, available):
        self.save_btn.setEnabled(available)
        self.reload_btn.setEnabled(available)
        self.stack.setEnabled(available)
        self.launch_btn.setEnabled(available)

    def choose_game(self):
        if self.dirty:
            if QMessageBox.question(self, tr("Unsaved changes"), tr("Discard unsaved changes?")) != QMessageBox.Yes:
                return
        folder = QFileDialog.getExistingDirectory(self, tr("Select game folder"), str(self.game or Path.home()))
        if folder:
            candidate = Path(folder)
            if not valid_game(candidate):
                QMessageBox.critical(self, tr("Load failed"), tr("Select a valid game folder containing speed.exe and the five RDD INI files."))
                return
            old = self.game
            self.game = candidate
            if self.reload(initial=True):
                try:
                    save_preferences(game=str(candidate))
                except OSError as e:
                    QMessageBox.warning(self, tr("Preferences failed"), str(e))
            else:
                self.game = old
                if old is not None:
                    self.reload(initial=True)

    def build_general_page(self):
        lay = self.pages["General"].root_layout
        lay.addWidget(SectionHeader("General", "Configure the authorized career profile and core status of the mod."))

        cards = QHBoxLayout()
        self.card_profile = Card("Profile", "—", COLORS["accent"])
        self.card_race = Card("Races", "—", COLORS["accent2"])
        self.card_police = Card("Police", "—", COLORS["accent3"])
        self.card_trials = Card("Time Trials", "—", COLORS["danger"])
        cards.addWidget(self.card_profile)
        cards.addWidget(self.card_race)
        cards.addWidget(self.card_police)
        cards.addWidget(self.card_trials)

        self.card_traffic = Card(
            "Traffic", "Original",
            COLORS["accent2"]
        )

        cards.addWidget(self.card_traffic)
        lay.addLayout(cards)

        global_block, global_layout = self.section_block(
            "Quick difficulty setup"
        )

        global_layout.addWidget(QLabel(
            tr("Apply a shared difficulty to races, police and time trials. "
            "Traffic remains independent.")
        ))

        global_row = QHBoxLayout()

        self.global_mode = InternalCombo()
        self.global_mode.addItems([
            "Original","Easy","Normal","Hard",
            "Nightmare","Impossible"
        ])

        self.global_mode.setCurrentText("Normal")

        global_row.addWidget(self.global_mode, 1)

        apply_global = QPushButton(tr("Apply to all"))
        apply_global.clicked.connect(self.apply_global_mode)

        global_row.addWidget(apply_global)

        global_layout.addLayout(global_row)

        lay.addWidget(global_block)

        block, bl = self.section_block("Core settings")
        self.general_game = QLabel("")
        bl.addWidget(self.general_game)

        bl.addWidget(QLabel(tr("Exact in-game profile name")))
        self.profile_edit = QLineEdit()
        self.profile_edit.textChanged.connect(self.mark_dirty)
        self.profile_edit.textChanged.connect(
            lambda value: self.card_profile.body.setText(value or "—")
        )
        bl.addWidget(self.profile_edit)

        self.cb_enabled = QCheckBox(tr("Enable RDD"))
        self.cb_enabled.stateChanged.connect(self.mark_dirty)
        bl.addWidget(self.cb_enabled)

        self.cb_preview = QCheckBox(tr("Preview only (no gameplay changes)"))
        self.cb_preview.stateChanged.connect(self.mark_dirty)
        bl.addWidget(self.cb_preview)

        self.widgets["flag::main/General/Enabled"] = self.cb_enabled
        self.widgets["flag::main/General/PreviewOnly"] = self.cb_preview

        btns = QHBoxLayout()
        defaults = QPushButton(tr("Load recommended defaults"))
        defaults.clicked.connect(self.load_defaults)
        btns.addWidget(defaults)

        open_scripts = QPushButton(tr("Open scripts folder"))
        open_scripts.clicked.connect(self.open_scripts_folder)
        btns.addWidget(open_scripts)
        btns.addStretch()

        bl.addLayout(btns)
        lay.addWidget(block)
        lay.addStretch()

    def apply_global_mode(self):

        value = self.global_mode.currentText()

        for key in ("Races","Police","TimeTrials"):

            self.widgets[
                f"mode::{key}"
            ].setCurrentText(value if key != "Police" or value != "Custom" else self.widgets["mode::Police"].currentText())

        self.refresh_summary()
        self.mark_dirty()

    def build_mode_page_common(self, name, subtitle, combo_key, chart_title, indices, flag_keys):
        lay = self.pages[name].root_layout
        lay.addWidget(SectionHeader(name, subtitle))

        top = QHBoxLayout()

        left_block, left_lay = self.section_block("Selected difficulty")
        combo = InternalCombo()
        combo.addItems(MODES)
        combo.currentTextChanged.connect(self.mark_dirty)
        combo.currentTextChanged.connect(lambda _: self.refresh_summary())
        left_lay.addWidget(combo)

        descriptions = {
            "Original": "Native game behavior for this module.",
            "Easy": "Gentler difficulty progression.",
            "Normal": "Balanced progressive challenge.",
            "Hard": "More demanding campaign progression.",
            "Nightmare": "Very demanding progression.",
            "Impossible": "Extreme challenge.",
            "Custom": "Uses your own multiplier curves."
        }

        description = QLabel(
            tr(descriptions[combo.currentText()])
        )

        description.setWordWrap(True)
        description.setMaximumWidth(265)
        description.setObjectName("Tiny")

        combo.currentTextChanged.connect(
            lambda _: description.setText(
                tr(descriptions.get(combo.currentText(), ""))
            )
        )

        left_lay.addWidget(description)

        left_block.setMinimumWidth(250)

        for fk in flag_keys:
            cb = QCheckBox(tr(fk[-1]))
            cb.stateChanged.connect(self.mark_dirty)
            left_lay.addWidget(cb)
            self.widgets[f"flag::{fk[0]}/{fk[1]}/{fk[2]}"] = cb

        left_lay.addStretch()
        top.addWidget(left_block, 0)

        chart = CurvePreview(chart_title, indices)
        chart.set_custom_provider(self.custom_provider)
        top.addWidget(chart, 1)

        self.widgets[f"mode::{combo_key}"] = combo
        self.widgets[f"chart::{combo_key}"] = chart

        lay.addLayout(top)

        info = Card(
            "How to read this graph",
            "These are requested engine multipliers across the Blacklist. They show progression from Sonny (#15) to Razor (#1).",
            COLORS["accent"]
        )
        lay.addWidget(info)
        lay.addStretch()

    def build_races_page(self):
        flags = [
            ("performance","DriveSpeed","EnableAutomatic","Drive speed"),
            ("performance","Skill","EnableAutomatic","Driver skill"),
            ("performance","ShortcutChance","EnableAutomatic","Shortcut selection"),
            ("performance","AdaptiveDriving","VelocityBalance","Velocity balance"),
            ("performance","Career","EnableAutomatic","Career performance"),
            ("performance","Speed","EnableAutomatic","Top speed"),
            ("performance","AdaptiveDriving","Enabled","Adaptive driving"),
            ("performance","AdaptiveDriving","Stability","Adaptive stability"),
        ]
        self.build_mode_page_common(
            "Races",
            "Career difficulty progression for rival performance and adaptive driving.",
            "Races",
            "Races progression",
            [0,1],
            flags
        )

    def build_police_page(self):
        lay = self.pages["Police"].root_layout
        lay.addWidget(SectionHeader("Police", tr("V248 native balance | applies on game restart")))
        top = QHBoxLayout()
        block, bl = self.section_block("Selected difficulty")
        combo = InternalCombo()
        combo.addItems(POLICE_MODES)
        self.widgets["mode::Police"] = combo
        bl.addWidget(combo)
        bl.addWidget(QLabel(tr("Blacklist rank")))
        self.police_rank = QComboBox()
        for rank in range(15, 0, -1):
            self.police_rank.addItem(f"#{rank} — {BLACKLIST_NAMES[rank]}", rank)
        bl.addWidget(self.police_rank)
        self.police_intensity = QLabel("—")
        self.police_intensity.setWordWrap(True)
        bl.addWidget(self.police_intensity)
        self.police_saved_label = QLabel("—")
        self.police_saved_label.setWordWrap(True)
        bl.addWidget(self.police_saved_label)
        bl.addStretch()
        top.addWidget(block)
        chart = PoliceCurvePreview()
        self.widgets["chart::Police"] = chart
        top.addWidget(chart, 1)
        lay.addLayout(top)
        warning = Card("Important", "Static VLT patch affects the whole game, not only the authorized save. Use the matching career. Original removes the RDD patch. Progression updates between sessions. Custom police curves are not supported.", COLORS["accent"])
        warning.body.setStyleSheet("font-size: 14px; font-weight: normal;")
        lay.addWidget(warning)
        combo.currentTextChanged.connect(self.mark_dirty)
        combo.currentTextChanged.connect(lambda _: self.refresh_summary())
        self.police_rank.currentIndexChanged.connect(self.mark_dirty)
        self.police_rank.currentIndexChanged.connect(lambda _: self.refresh_all_charts())
        lay.addStretch()

    def build_time_page(self):
        flags = [
            ("time","TimeTrials","EnableAutomatic","Automatic time adjustments"),
            ("time","TimeTrials","EnableProportional","Proportional time scaling"),
        ]
        self.build_mode_page_common(
            "Time Trials",
            "Time budget progression for Tollbooth events and similar time-based challenges.",
            "TimeTrials",
            "Time Trial progression",
            [3],
            flags
        )

    def build_traffic_page(self):
        lay = self.pages["Traffic"].root_layout
        lay.addWidget(SectionHeader("Traffic", "Independent traffic preference. It no longer scales with campaign progression."))

        row = QHBoxLayout()

        block1, b1 = self.section_block("Traffic preference")
        self.traffic_preset = InternalCombo()
        self.traffic_preset.addItems(["Original","Disabled","Very Low","Low","Medium","High","Maximum","Custom"])
        self.traffic_preset.currentTextChanged.connect(self.on_traffic_preset_changed)
        self.traffic_preset.currentTextChanged.connect(self.mark_dirty)
        b1.addWidget(self.traffic_preset)

        self.traffic_slider = QSlider(Qt.Horizontal)
        self.traffic_slider.setRange(0, 100)
        self.traffic_slider.valueChanged.connect(self.mark_dirty)
        self.traffic_slider.valueChanged.connect(self.refresh_traffic_label)
        b1.addWidget(self.traffic_slider)

        self.traffic_value = QLabel(tr("Traffic density: Original"))
        b1.addWidget(self.traffic_value)

        self.cb_traffic_enable = QCheckBox(tr("Apply selected traffic density"))
        self.cb_traffic_enable.stateChanged.connect(self.mark_dirty)
        self.widgets["flag::traffic/Traffic/EnableAutomatic"] = self.cb_traffic_enable
        b1.addWidget(self.cb_traffic_enable)

        row.addWidget(block1, 0)

        block2, b2 = self.section_block("Explanation")
        b2.addWidget(QLabel(tr("Original keeps the native event value.")))
        b2.addWidget(QLabel(tr("Disabled forces 0% traffic in normal traffic-enabled events.")))
        b2.addWidget(QLabel(tr("Custom lets you choose any value from 0% to 100%.")))
        b2.addStretch()
        row.addWidget(block2, 1)

        lay.addLayout(row)
        lay.addStretch()

    def build_advanced_page(self):
        lay = self.pages["Advanced"].root_layout
        lay.addWidget(SectionHeader("Advanced", "Custom curves and experimental systems. Custom values are only used when a module is set to Custom."))

        block, bl = self.section_block("Custom curves")
        self.custom_table = QTableWidget(4, 7)
        self.custom_table.setHorizontalHeaderLabels([tr("Field")] + [f"#{r}" for r in RANKS])
        self.custom_table.verticalHeader().setVisible(False)

        self.custom_table.horizontalHeader().setSectionResizeMode(
            QHeaderView.Stretch
        )

        self.custom_table.horizontalHeader().setSectionResizeMode(
            0, QHeaderView.ResizeToContents
        )

        self.custom_table.verticalHeader().setDefaultSectionSize(40)
        self.custom_table.setAlternatingRowColors(True)
        self.custom_table.setMinimumHeight(260)
        self.custom_table.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)

        for row, field in enumerate(FIELDS):
            item = QTableWidgetItem(tr(field))
            item.setFlags(Qt.ItemIsEnabled)
            self.custom_table.setItem(row, 0, item)
            for col, rank in enumerate(RANKS, start=1):
                edit = QTableWidgetItem("")
                edit.setTextAlignment(Qt.AlignCenter)
                self.custom_table.setItem(row, col, edit)

        self.custom_table.setRowHidden(2, True)  # legacy PoliceIndex, retained for preset compatibility
        self.custom_table.itemChanged.connect(self.mark_dirty)
        self.custom_table.itemChanged.connect(
            lambda _: self.refresh_all_charts()
        )
        bl.addWidget(self.custom_table)

        flags_layout = QGridLayout()
        adv_flags = [
            ("performance","DrivingAnalytics","Enabled","Driving analytics"),
            ("performance","NitrousAnalytics","Enabled","Nitrous analytics"),
            ("performance","NitrousAnalytics","PidSampling","PID sampling"),
            ("performance","RecoveryAnalytics","Enabled","Recovery analytics"),
            ("performance","RecoveryAnalytics","TemporalDetection","Temporal detection"),
            ("performance","RecoveryAnalytics","Assistance","Experimental reverse assistance"),
            ("performance","NitrousAnalytics","DirectHook","Experimental direct NOS hook"),
        ]
        for idx, fk in enumerate(adv_flags):
            cb = QCheckBox(tr(fk[-1]))
            cb.stateChanged.connect(self.mark_dirty)
            flags_layout.addWidget(cb, idx//2, idx%2)
            self.widgets[f"flag::{fk[0]}/{fk[1]}/{fk[2]}"] = cb

        bl.addLayout(flags_layout)
        lay.addWidget(block)
        lay.addStretch()

    def build_profiles_page(self):
        lay = self.pages["Profiles"].root_layout
        lay.addWidget(SectionHeader("Profiles", "Export and import configuration presets as JSON."))

        row = QHBoxLayout()

        block1, b1 = self.section_block("Preset management")
        btn_export = QPushButton(tr("Export preset JSON"))
        btn_export.clicked.connect(self.export_profile)
        b1.addWidget(btn_export)

        btn_import = QPushButton(tr("Import preset JSON"))
        btn_import.clicked.connect(self.import_profile)
        b1.addWidget(btn_import)

        b1.addStretch()
        row.addWidget(block1)

        block2, b2 = self.section_block("Notes")
        b2.addWidget(QLabel(tr("Importing a preset only updates the UI.")))
        b2.addWidget(QLabel(tr("Use Save configuration to write the changes to the INI files.")))
        b2.addWidget(QLabel(tr("Your savegame is not modified by this tool.")))
        b2.addStretch()
        row.addWidget(block2)

        lay.addLayout(row)
        lay.addStretch()

    def build_diagnostics_page(self):
        lay = self.pages["Diagnostics"].root_layout
        lay.addWidget(SectionHeader("Diagnostics", "Preview the latest log and export it when needed."))

        settings_block, settings_layout = self.section_block(
            "Diagnostics configuration"
        )

        self.diagnostic_level = InternalCombo()
        self.diagnostic_level.addItems(
            ["Minimal", "Standard", "Debug"]
        )
        self.diagnostic_level.setCurrentText("Standard")

        self.diagnostic_level.currentTextChanged.connect(
            self.mark_dirty
        )

        settings_layout.addWidget(self.diagnostic_level)

        settings_layout.addWidget(QLabel(
            tr("Minimal: 10 seconds | Standard: 3 seconds | Debug: 1 second")
        ))

        lay.addWidget(settings_block)

        block, bl = self.section_block("Latest log preview")
        self.log_text = QTextEdit()
        self.log_text.setReadOnly(True)
        self.log_text.setMinimumHeight(420)
        bl.addWidget(self.log_text)

        row = QHBoxLayout()
        btn_refresh = QPushButton(tr("Refresh log preview"))
        btn_refresh.clicked.connect(self.load_log_preview)
        row.addWidget(btn_refresh)

        btn_export = QPushButton(tr("Export full log"))
        btn_export.clicked.connect(self.export_log)
        row.addWidget(btn_export)

        row.addStretch()
        bl.addLayout(row)

        lay.addWidget(block)
        lay.addStretch()

    def custom_provider(self, indices):
        out = []
        for idx in indices:
            field = FIELDS[idx]
            row = []
            for rank in RANKS:
                col = RANKS.index(rank) + 1
                item = self.custom_table.item(idx, col)
                lo, hi = BOUNDS[idx]
                value = safe_float(item.text(), 100.0)
                if not math.isfinite(value) or not lo <= value <= hi:
                    value = 100.0
                row.append(value)
            out.append(row)
        return out

    def load_defaults(self):
        if QMessageBox.question(self, tr("Defaults"), tr("Load recommended Normal settings?")) != QMessageBox.Yes:
            return

        self.profile_edit.setText(self.profile_edit.text())
        self.cb_enabled.setChecked(True)
        self.cb_preview.setChecked(False)

        self.widgets["mode::Races"].setCurrentText("Normal")
        self.widgets["mode::Police"].setCurrentText("Normal")
        self.widgets["mode::TimeTrials"].setCurrentText("Normal")

        for k, sec, key, default, _ in FLAGS:
            name = f"flag::{k}/{sec}/{key}"
            if name in self.widgets:
                self.widgets[name].setChecked(bool(default))

        if not self.profile_edit.text().strip():
            self.cb_enabled.setChecked(False)
        self.traffic_preset.setCurrentText("Original")
        self.traffic_slider.setValue(35)
        self.diagnostic_level.setCurrentText("Standard")

        for i, field in enumerate(FIELDS):
            for j, rank in enumerate(RANKS):
                self.custom_table.item(i, j+1).setText(str(CURVES["Normal"][i][j]))

        self.refresh_all_charts()
        self.refresh_summary()
        self.refresh_traffic_label()
        self.mark_dirty()

    def open_scripts_folder(self):
        p = self.game / "scripts"
        if p.exists():
            os.startfile(str(p))

    def on_traffic_preset_changed(self):
        preset = self.traffic_preset.currentText()
        mapping = {
            "Original": -1,
            "Disabled": 0,
            "Very Low": 10,
            "Low": 25,
            "Medium": 50,
            "High": 75,
            "Maximum": 100,
        }
        if preset == "Custom":
            self.traffic_slider.setEnabled(True)
        else:
            self.traffic_slider.setEnabled(False)
            self.traffic_slider.setValue(mapping[preset])
        self.refresh_traffic_label()

    def refresh_traffic_label(self):
        preset = self.traffic_preset.currentText()

        if hasattr(self, "card_traffic"):

            value = (
                "Original"
                if preset == "Original"
                else f"{self.traffic_slider.value()}%"
            )

            self.card_traffic.body.setText(tr(value))

        if preset == "Original":
            self.traffic_value.setText(tr("Traffic density: Original"))
        elif preset == "Custom":
            self.traffic_value.setText(tr("Traffic density: ") + f"{self.traffic_slider.value()}%")
        else:
            self.traffic_value.setText(tr("Traffic density: ") + f"{self.traffic_slider.value()}%")

    def refresh_all_charts(self):
        if hasattr(self, "police_rank"):
            rank = self.police_rank.currentData() or 15
            mode = self.widgets["mode::Police"].currentText()
            self.widgets["chart::Police"].rank = rank
            try:
                value = 0 if mode == "Original" else police_catalog()[mode][str(rank)]
                self.police_intensity.setText(tr("Reference intensity: {value:.2f}%").format(value=100*value))
                self.police_intensity.setStyleSheet("color: " + POLICE_COLORS.get(mode, "#9ca3af"))
            except Exception:
                self.police_intensity.setText(tr("Catalog unavailable"))
        if hasattr(self, "police_saved_label"):
            try:
                saved = police_state(self.game)
                same = saved["mode"] == mode and saved["blacklist_rank"] == rank
                label = tr("Saved profile: {mode} · #{rank}").format(mode=tr(saved["mode"]), rank=saved["blacklist_rank"])
                self.police_saved_label.setText(label + "\n" + tr("Police selection saved" if same else "Pending police selection"))
            except Exception:
                self.police_saved_label.setText(tr("Saved profile unavailable"))
        for key in ("Races", "Police", "TimeTrials"):
            self.widgets[f"chart::{key}"].set_mode(self.widgets[f"mode::{key}"].currentText())
            self.widgets[f"chart::{key}"].update()

    def refresh_summary(self):
        self.card_profile.body.setText(self.profile_edit.text() or "—")
        self.card_race.body.setText(tr(self.widgets["mode::Races"].currentText()))
        self.card_police.body.setText(tr(self.widgets["mode::Police"].currentText()))
        self.card_trials.body.setText(tr(self.widgets["mode::TimeTrials"].currentText()))
        self.refresh_all_charts()

    def snapshot(self):
        profile = self.profile_edit.text()
        if len(profile.encode("utf-8")) > 32 or profile != profile.strip() or any(ord(c) in (0, 10, 13) for c in profile):
            raise ValueError(tr("Invalid profile name"))
        if not profile and self.cb_enabled.isChecked():
            raise ValueError(tr("Enter a profile name before enabling RDD."))

        races_mode = self.widgets["mode::Races"].currentText()
        police_mode = self.widgets["mode::Police"].currentText()
        trials_mode = self.widgets["mode::TimeTrials"].currentText()

        if races_mode not in MODES or police_mode not in MODES or trials_mode not in MODES:
            raise ValueError("Invalid difficulty mode.")

        if self.traffic_preset.currentText() == "Original":
            density = -1
        elif self.traffic_preset.currentText() == "Custom":
            density = self.traffic_slider.value()
        else:
            density = self.traffic_slider.value()

        if density < -1 or density > 100:
            raise ValueError("Traffic density must be between -1 and 100.")

        custom = {}
        for i, field in enumerate(FIELDS):
            lo, hi = BOUNDS[i]
            for j, rank in enumerate(RANKS):
                text = self.custom_table.item(i, j+1).text().strip()
                value = float(text)
                if not math.isfinite(value) or value < lo or value > hi:
                    raise ValueError(f"{field} #{rank}: expected {lo}–{hi}")
                custom[f"{field}.{rank}"] = value

        flags = {}
        for k, sec, key, _, _ in FLAGS:
            name = f"flag::{k}/{sec}/{key}"
            if name in self.widgets:
                flags[f"{k}/{sec}/{key}"] = 1 if self.widgets[name].isChecked() else 0

        return {
            "profile": profile,
            "police_rank": self.police_rank.currentData(),
            "modes": {
                "Races": races_mode,
                "Police": police_mode,
                "TimeTrials": trials_mode,
            },
            "density": density,
            "diagnostics": self.diagnostic_level.currentText(),
            "custom": custom,
            "flags": flags,
        }

    def save(self):
        try:
            if self.cfg is None:
                raise RuntimeError(tr("Load a valid configuration first"))

            d = validate_preset(self.snapshot())
            cfg = read_configs(self.game)

            setval(cfg["main"], "General", "AllowedProfile", d["profile"])
            setval(cfg["main"], "General", "CareerOnly", 1)
            setval(cfg["main"], "General", "Enabled", d["flags"]["main/General/Enabled"])
            setval(cfg["main"], "General", "PreviewOnly", d["flags"]["main/General/PreviewOnly"])

            for sec, val in d["modes"].items():
                setval(cfg["main"], sec, "Mode", val)

            setval(
                cfg["main"], "Diagnostics", "Level",
                d["diagnostics"]
            )

            setval(cfg["main"], "Traffic", "Mode", "Original")
            setval(cfg["traffic"], "Traffic", "Density", d["density"])

            for key, val in d["custom"].items():
                field, rank = key.split(".")
                setval(cfg["main"], "Custom." + field, rank, val)

            for path, val in d["flags"].items():
                k, sec, key = path.split("/")
                setval(cfg[k], sec, key, val)

            mode = d["modes"]["Police"]
            if mode not in POLICE_MODES:
                raise ValueError(tr("Custom police mode is not supported"))
            if mode != "Original" and (not d["flags"]["main/General/Enabled"] or d["flags"]["main/General/PreviewOnly"]):
                raise ValueError(tr("Select Police Original before disabling RDD or enabling Preview Only."))
            if running():
                raise RuntimeError(tr("Close speed.exe before saving."))
            # The old ASI must stay in Original; the native patch has its own state.
            police_catalog()
            rank = self.police_rank.currentData()
            manager = runtime()
            manager.data(mode, rank)
            manager.state(self.game)
            backup = save_configs(self.game, cfg)
            try:
                manager.apply(self.game, mode, rank)
            except Exception:
                for name in FILES.values():
                    shutil.copy2(backup / name, self.game / "scripts" / name)
                raise
            self.cfg = read_configs(self.game)
            self.refresh_all_charts()
            self.dirty = False
            self.footer_label.setText(tr("Saved — restart game"))
            self.header_status.setText(tr("Saved — restart game"))
            QMessageBox.information(self, tr("Saved"), tr("Configuration saved.") + "\n" + tr("Restart the game.") + "\n\n" + tr("Backup:") + f"\n{backup}")
            return True
        except Exception as e:
            QMessageBox.critical(self, tr("Save failed"), str(e))
            return False

    def launch_game(self):
        if self.session_process is not None or not self.save():
            return
        try:
            self.session_runtime = runtime()
            self.session_data = self.session_runtime.begin(self.game)
        except Exception as e:
            QMessageBox.warning(self, "RDD", str(e))
            return
        self.session_process = QProcess(self)
        self.session_process.setWorkingDirectory(str(self.game))
        self.session_process.setProcessChannelMode(QProcess.MergedChannels)
        self.session_process.finished.connect(self.session_finished)
        self.session_process.errorOccurred.connect(self.session_error)
        self.centralWidget().setEnabled(False)
        self.session_process.start(str(self.game / "speed.exe"), [])

    def session_error(self, error):
        if self.session_process is not None and self.session_process.state() == QProcess.NotRunning:
            self.session_finished(-1, None)

    def session_finished(self, code, status):
        process = self.session_process
        if process is None:
            return
        self.session_process = None
        process.deleteLater()
        self.centralWidget().setEnabled(True)
        warning = None
        try:
            if status != QProcess.NormalExit:
                raise RuntimeError("Game did not exit normally; profile preserved.")
            self.session_runtime.finish(self.session_data, code)
        except Exception as e:
            warning = str(e)
        self.reload(initial=True)
        if warning:
            QMessageBox.warning(self, "RDD", warning)
        else:
            self.footer_label.setText(tr("Session closed | profile reloaded"))


    def export_profile(self):
        try:
            d = self.snapshot()
            path, _ = QFileDialog.getSaveFileName(self, tr("Export preset"), "", "RDD preset (*.json)")
            if path:
                Path(path).write_text(json.dumps(d, indent=2), encoding="utf-8")
        except Exception as e:
            QMessageBox.critical(self, tr("Export failed"), str(e))

    def import_profile(self):
        path, _ = QFileDialog.getOpenFileName(self, tr("Import preset"), "", "RDD preset (*.json)")
        if not path:
            return
        try:
            d = validate_preset(
                json.loads(
                    Path(path).read_text(encoding="utf-8-sig")
                )
            )

            self.diagnostic_level.setCurrentText(
                d["diagnostics"]
            )
            self.profile_edit.setText(d["profile"])
            self.widgets["mode::Races"].setCurrentText(d["modes"]["Races"])
            self.widgets["mode::Police"].setCurrentText(d["modes"]["Police"] if d["modes"]["Police"] in POLICE_MODES else "Original")
            rank = d.get("police_rank")
            if type(rank) is int and 1 <= rank <= 15:
                self.police_rank.setCurrentIndex(self.police_rank.findData(rank))
            self.widgets["mode::TimeTrials"].setCurrentText(d["modes"]["TimeTrials"])

            dens = int(d["density"])
            preset_map = {-1:"Original",0:"Disabled",10:"Very Low",25:"Low",50:"Medium",75:"High",100:"Maximum"}
            if dens in preset_map:
                self.traffic_preset.setCurrentText(preset_map[dens])
            else:
                self.traffic_preset.setCurrentText("Custom")
                self.traffic_slider.setValue(dens)

            for i, field in enumerate(FIELDS):
                for j, rank in enumerate(RANKS):
                    self.custom_table.item(i, j+1).setText(str(d["custom"][f"{field}.{rank}"]))

            for path_key, val in d["flags"].items():
                name = "flag::" + path_key
                if name in self.widgets:
                    self.widgets[name].setChecked(bool(val))

            self.on_traffic_preset_changed()
            self.refresh_summary()
            self.refresh_traffic_label()
            self.mark_dirty()
            self.footer_label.setText(tr("Preset loaded — unsaved"))
        except Exception as e:
            QMessageBox.critical(self, tr("Import failed"), str(e))

    def load_log_preview(self):
        try:
            p = self.game / "scripts" / "ReduxDynamicDifficulty.log"
            from collections import deque
            with p.open(encoding="utf-8-sig", errors="replace") as f:
                lines = deque((line.rstrip("\r\n") for line in f), maxlen=120)
            self.log_text.setPlainText("\n".join(lines))
        except Exception:
            self.log_text.setPlainText(tr("No log available. Launch the game to generate one."))

    def export_log(self):
        try:
            src = self.game / "scripts" / "ReduxDynamicDifficulty.log"
            dst, _ = QFileDialog.getSaveFileName(self, tr("Export log"), "RDD_Diagnostics.txt", "Text (*.txt)")
            if dst:
                shutil.copy2(src, dst)
        except Exception as e:
            QMessageBox.critical(self, tr("Export failed"), str(e))

    def reload(self, initial=False):
        if not initial and self.dirty:
            if QMessageBox.question(self, tr("Reload"), tr("Discard unsaved changes?")) != QMessageBox.Yes:
                return False
        try:
            if not valid_game(self.game):
                raise ValueError(tr("Select a valid game folder containing speed.exe and the five RDD INI files."))
            candidate = read_configs(self.game)
            c = candidate["main"]
            validate_preset({
                "profile": c.get("General", "AllowedProfile", fallback="ReduxTest"),
                "modes": {k: c.get(k, "Mode", fallback="Normal") for k in ("Races", "Police", "TimeTrials")},
                "density": int(candidate["traffic"].get("Traffic", "Density", fallback="-1")),
                "diagnostics": c.get("Diagnostics", "Level", fallback="Standard"),
                "custom": {f"{field}.{rank}": float(c.get("Custom."+field, str(rank), fallback=str(CURVES["Normal"][i][j]))) for i, field in enumerate(FIELDS) for j, rank in enumerate(RANKS)},
                "flags": {f"{k}/{sec}/{key}": int(candidate[k].get(sec, key, fallback=str(default))) for k, sec, key, default, _ in FLAGS}
            })
            self.cfg = candidate

            self.general_game.setText(str(self.game))

            level = c.get(
                "Diagnostics","Level",fallback="Standard"
            )

            self.diagnostic_level.setCurrentText(
                level if level in (
                    "Minimal","Standard","Debug"
                ) else "Standard"
            )
            self.profile_edit.setText(c.get("General", "AllowedProfile", fallback="ReduxTest"))
            self.cb_enabled.setChecked(c.get("General", "Enabled", fallback="1") == "1")
            self.cb_preview.setChecked(c.get("General", "PreviewOnly", fallback="0") == "1")

            self.widgets["mode::Races"].setCurrentText(c.get("Races", "Mode", fallback="Normal"))
            native = police_state(self.game)
            police_catalog()
            self.widgets["mode::Police"].setCurrentText(native["mode"])
            self.police_rank.setCurrentIndex(self.police_rank.findData(native["blacklist_rank"]))
            self.widgets["mode::TimeTrials"].setCurrentText(c.get("TimeTrials", "Mode", fallback="Normal"))

            flag_defaults = {(k,sec,key):default for k,sec,key,default,_ in FLAGS}
            flag_labels = {(k,sec,key):label for k,sec,key,_,label in FLAGS}

            for k, sec, key, default, label in FLAGS:
                name = f"flag::{k}/{sec}/{key}"
                if name in self.widgets:
                    value = self.cfg[k].get(sec, key, fallback=str(default)) == "1"
                    self.widgets[name].setText(tr(label))
                    self.widgets[name].setChecked(value)

            density = safe_int(self.cfg["traffic"].get("Traffic", "Density", fallback="-1"), -1)
            reverse_map = {-1:"Original", 0:"Disabled", 10:"Very Low", 25:"Low", 50:"Medium", 75:"High", 100:"Maximum"}
            if density in reverse_map:
                self.traffic_preset.setCurrentText(reverse_map[density])
            else:
                self.traffic_preset.setCurrentText("Custom")
                self.traffic_slider.setValue(max(0, min(100, density)))
            if density in reverse_map and density != -1:
                self.traffic_slider.setValue(density)

            for i, field in enumerate(FIELDS):
                for j, rank in enumerate(RANKS):
                    val = c.get("Custom." + field, str(rank), fallback=str(CURVES["Normal"][i][j]))
                    self.custom_table.item(i, j+1).setText(val)
                    self.custom_edits[(field, rank)] = val

            self.on_traffic_preset_changed()
            self.refresh_summary()
            self.refresh_traffic_label()
            self.load_log_preview()

            for key in ("Races","Police","TimeTrials"):
                self.widgets[f"chart::{key}"].set_mode(self.widgets[f"mode::{key}"].currentText())


            self.dirty = False
            self.footer_label.setText(tr("Loaded existing configuration"))
            self.header_status.setText(tr("Loaded existing configuration"))
            self.set_available(True)
            return True
        except Exception as e:
            self.cfg = None
            self.set_available(False)
            self.general_game.setText(str(self.game or "—"))
            self.profile_edit.clear()
            self.cb_enabled.setChecked(False)
            for card in (self.card_profile, self.card_race, self.card_police, self.card_trials, self.card_traffic):
                card.body.setText("—")
            self.dirty = False
            self.footer_label.setText(tr("Configuration unavailable"))
            self.header_status.setText(tr("Configuration unavailable"))
            QMessageBox.critical(self, tr("Load failed"), str(e))
            return False

    def closeEvent(self, event):
        if self.session_process is not None:
            QMessageBox.warning(self, "RDD", tr("Close the game before closing the configurator."))
            event.ignore()
            return
        if self.dirty:
            if QMessageBox.question(self, tr("Exit"), tr("Discard unsaved changes?")) != QMessageBox.Yes:
                event.ignore()
                return
        event.accept()

if __name__ == "__main__":
    app = QApplication(sys.argv)
    app.setApplicationName("Redux Dynamic Difficulty")
    w = MainWindow()
    w.show()
    sys.exit(app.exec())
