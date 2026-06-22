import matplotlib.pyplot as plt
import numpy as np

# =============================================================================
# 1. KONFIGURACJA DANYCH I PARAMETRÓW (ŁATWA EDYCJA)
# =============================================================================

# Seria 1: Sygnał wejściowy 100 mV (Nastawy 0 do 10)
# Format: [V_DAC, Gain_dB]
SERIA_100MV = np.array([
    [0.0059991, -2.158107946],
    [0.0823351, -1.061134586],
    [0.155463,   0.859381468],
    [0.227008,   2.490084497],
    [0.299915,   4.629391809],
    [0.372013,   6.824732465],
    [0.444054,   9.289790949],
    [0.516261,  11.24585729],
    [0.589096,  13.60852342],
    [0.661688,  16.08824118],
    [0.734574967, 18.22102041]
])

# Seria 2: Sygnał wejściowy 10 mV (Nastawy 10 do 15)
# Format: [V_DAC, Gain_dB]
SERIA_10MV = np.array([
    [0.732676,  19.98261083],
    [0.805188,  21.47143457],
    [0.876777,  24.21920511],
    [0.9492,    26.44438589],
    [1.02121,   28.17971536],
    [1.093373,  31.51945123]
])

# Parametry linii producenta i korekcji
OFFSET_PRODUCENTA = -3.0          # Przesunięcie linii idealnej w dB
V_DAC_MAX_THEOR = 1.15            # Maksymalne napięcie dla rysowania linii teoretycznej

# Etykiety tekstowe
X_LABEL = r'Napięcie sterujące $V_{\mathrm{DAC}}$ [V]'
Y_LABEL = 'Wzmocnienie układu $A_V$ [dB]'
TITLE = 'Analiza liniowości charakterystyki przestrajania VGA AD8330'

# Style i kolory wizualne
COLOR_IDEAL = '#d62728'           # Profesjonalny czerwony dla linii idealnej
COLOR_SERIA_1 = '#1f77b4'         # Ciemniejszy niebieski dla punktów 100mV
COLOR_TREND_1 = '#1d3557'         # Bardzo ciemny granatowy dla linii trendu 1
COLOR_SERIA_2 = '#4ea8de'         # Jasny błękit dla punktów 10mV
COLOR_TREND_2 = '#0077b6'         # Średni niebieski dla linii trendu 2

SAVE_TO_FILE = True
FILE_NAME = 'wykres_vga_ad8330_trendy.pdf'
GRID_OPACITY = 0.25

# =============================================================================
# 2. USTAWIENIA STYLU POD LATEX
# =============================================================================
plt.rcParams.update({
    "text.usetex": False,            
    "font.family": "serif",         
    "font.size": 11,
    "axes.labelsize": 12,
    "axes.titlesize": 12,
    "xtick.labelsize": 10,
    "ytick.labelsize": 10,
    "figure.figsize": (7.5, 5.2),    # Lekko wyższy, aby pomieścić bogatą legendę
    "figure.dpi": 300
})

# =============================================================================
# 3. OBLICZENIA I REGRESJA LINIOWA
# =============================================================================

# --- 3.1. Parametry producenta (Ideału) ---
# Skoro Gain [dB] = V_DAC / 30mV, to współczynnik kierunkowy wynosi 1 / 0.030 = 33.333... dB/V
slope_ideal = 1.0 / 0.030
intercept_ideal = OFFSET_PRODUCENTA

v_dac_theoretical = np.linspace(0, V_DAC_MAX_THEOR, 200)
gain_db_theoretical = slope_ideal * v_dac_theoretical + intercept_ideal

# --- 3.2. Dopasowanie linii trendu dla Serii 1 (100 mV) ---
slope_1, intercept_1 = np.polyfit(SERIA_100MV[:, 0], SERIA_100MV[:, 1], 1)
trend_y_1 = slope_1 * SERIA_100MV[:, 0] + intercept_1

# --- 3.3. Dopasowanie linii trendu dla Serii 2 (10 mV) ---
slope_2, intercept_2 = np.polyfit(SERIA_10MV[:, 0], SERIA_10MV[:, 1], 1)
trend_y_2 = slope_2 * SERIA_10MV[:, 0] + intercept_2

# =============================================================================
# 4. GENEROWANIE WYKRESU
# =============================================================================
fig, ax = plt.subplots()

# 1. Rysowanie linii odniesienia producenta (przerywana)
label_ideal_txt = rf'Model producenta: $A_V = {slope_ideal:.2f} \cdot V_{{\mathrm{{DAC}}}} {intercept_ideal:+.2f}$'
ax.plot(v_dac_theoretical, gain_db_theoretical, color=COLOR_IDEAL, 
         linestyle='--', linewidth=1.5, label=label_ideal_txt, zorder=1)

# 2. Seria 1: Punkty pomiarowe (100 mV)
ax.scatter(SERIA_100MV[:, 0], SERIA_100MV[:, 1], color=COLOR_SERIA_1, 
           marker='o', s=35, label='Pomiary ($V_{\mathrm{in}} = 100$ mV)', zorder=4)

# 3. Seria 1: Linia trendu
label_trend_1_txt = rf'Trend (100 mV): $A_V = {slope_1:.2f} \cdot V_{{\mathrm{{DAC}}}} {intercept_1:+.2f}$'
ax.plot(SERIA_100MV[:, 0], trend_y_1, color=COLOR_TREND_1, 
        linestyle='-', linewidth=1.2, label=label_trend_1_txt, zorder=2)

# 4. Seria 2: Punkty pomiarowe (10 mV)
ax.scatter(SERIA_10MV[:, 0], SERIA_10MV[:, 1], color=COLOR_SERIA_2, 
           marker='s', s=35, label='Pomiary ($V_{\mathrm{in}} = 10$ mV)', zorder=5)

# 5. Seria 2: Linia trendu
label_trend_2_txt = rf'Trend (10 mV): $A_V = {slope_2:.2f} \cdot V_{{\mathrm{{DAC}}}} {intercept_2:+.2f}$'
ax.plot(SERIA_10MV[:, 0], trend_y_2, color=COLOR_TREND_2, 
        linestyle='-', linewidth=1.2, label=label_trend_2_txt, zorder=3)

# --- Formatowanie i Estetyka Osi ---
ax.set_xlabel(X_LABEL)
ax.set_ylabel(Y_LABEL)
ax.set_title(TITLE, pad=15)

# Zakresy osi z marginesem
ax.set_xlim(-0.02, 1.15)
ax.set_ylim(np.min(SERIA_100MV[:, 1]) - 3, np.max(SERIA_10MV[:, 1]) + 3)

# Dodanie siatki
ax.grid(True, which="both", ls="-", alpha=GRID_OPACITY)

# Umieszczenie legendy w lewym górnym rogu
ax.legend(loc='upper left', frameon=True, fancybox=False, edgecolor='black', fontsize=9.0)

plt.tight_layout()

# Zapis do wektorowego pliku PDF
if SAVE_TO_FILE:
    plt.savefig(FILE_NAME, bbox_inches='tight')
    print(f" Sukces! Wykres z analizą regresji został zapisany jako: {FILE_NAME}")

plt.show()