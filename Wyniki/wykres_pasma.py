import matplotlib.pyplot as plt
import numpy as np
from scipy import signal
from scipy.interpolate import interp1d

# =============================================================================
# 0. PRZEŁĄCZNIK TRYBU (WYBIERZ: '1:1' LUB '10:1')
# =============================================================================
TRYB_SONDY = '10:1'  # Zmień na '10:1' dla drugiego filtra

# =============================================================================
# 1. KONFIGURACJA DANYCH I ZAPISU W ZALEŻNOŚCI O TRYBU
# =============================================================================
if TRYB_SONDY == '1:1':
    TITLE = 'Charakterystyka częstotliwościowa - Tłumik 1:1'
    FILE_NAME = 'wykres_pasma_1.pdf'
    FREQ_DATA = np.array([0.1, 0.2, 0.5, 1, 2, 5, 10, 15, 20, 30, 40, 50])
    MAG_DATA = np.array([126.0, 129.0, 129.0, 128.0, 127.0, 121.0, 111.0, 98.5, 85.0, 63.5, 44.0, 32.0])
else:
    TITLE = 'Charakterystyka częstotliwościowa - Tłumik 10:1'
    FILE_NAME = 'wykres_pasma_10.pdf'
    FREQ_DATA = np.array([0.1, 0.2, 0.5, 1, 2, 5, 10, 15, 20, 30, 40, 50])
    MAG_DATA = np.array([154.3, 155.3, 146.8, 147.2, 145.5, 142.3, 131.6, 105, 90, 70, 50, 37])

# Stałe globalne
SAVE_TO_FILE = True             # Czy zapisać wykres do pliku?
GRID_OPACITY = 0.3               # Przezroczystość siatki

# Parametry filtra Bessela (architektura pi: C1 - L1 - C2)
Z_IN = 100.0       # Impedancja źródła (Om)
Z_OUT = 100.0      # Impedancja obciążenia (Om)
C1 = 150e-12       # Pierwsza pojemność (150 pF)
L1 = 680e-9        # Indukcyjność (680 nH)
C2 = 22e-12        # Druga pojemność (22 pF)

# Etykiety osi
X_LABEL = r'Częstotliwość $f$ [MHz]'
Y_LABEL = r'Wzmocnienie względne $A_V$ [dB]'
LABEL_MEASURED = 'Pomiary'
LABEL_BESSEL = 'Teoria (Bessel 3. rz.)'
LABEL_3DB = 'Poziom $-3$ dB'

# Wizualia
COLOR_MEASURED = '#1f77b4'       # Niebieski pomiarowy
COLOR_BESSEL = '#d62728'          # Czerwony teoretyczny
COLOR_3DB = '#7f7f7f'             # Szary neutralny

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
    "figure.figsize": (7.5, 5.0),   
    "figure.dpi": 300
})

# =============================================================================
# 3. OBLICZENIA I INTERPOLACJA
# =============================================================================

# --- Dane pomiarowe ---
mag_max = np.max(MAG_DATA)
mag_db = 20 * np.log10(MAG_DATA / mag_max)

# --- Model teoretyczny Bessela ---
A = L1 * C1 * C2 * Z_OUT
B = L1 * C1 + L1 * C2 + (L1 * C2 * Z_OUT / Z_IN)
C = C1 * Z_OUT + C2 * Z_OUT + (L1 / Z_IN)
D = 1 + (Z_OUT / Z_IN)

freq_bessel_mhz = np.logspace(np.log10(0.1), np.log10(50), 1000)
w = 2 * np.pi * (freq_bessel_mhz * 1e6)
num = [Z_OUT / Z_IN]
den = [A, B, C, D]
_, h_bessel = signal.freqs(num, den, worN=w)
bessel_db = 20 * np.log10(np.abs(h_bessel))
bessel_db = bessel_db - bessel_db[0]

# --- Szukanie punktów -3 dB ---
interp_meas = interp1d(mag_db, FREQ_DATA, bounds_error=False, fill_value="extrapolate")
f_3db_meas = float(interp_meas(-3.0))

interp_bessel = interp1d(bessel_db, freq_bessel_mhz, bounds_error=False, fill_value="extrapolate")
f_3db_bessel = float(interp_bessel(-3.0))

# --- Wyznaczanie nachylenia (Aproksymacja dla pasma zaporowego f > 30 MHz) ---
# Wybieramy punkty końcowe do obliczenia nachylenia w dB/dekadę
idx_slope = FREQ_DATA >= 30
slope_x = np.log10(FREQ_DATA[idx_slope])
slope_y = mag_db[idx_slope]
poly = np.polyfit(slope_x, slope_y, 1)
measured_slope = poly[0]  # Współczynnik kierunkowy to bezpośrednio dB/decade

# =============================================================================
# 4. GENEROWANIE WYKRESU
# =============================================================================
fig, ax = plt.subplots()

# 1. Poziom -3 dB
ax.axhline(y=-3.0, color=COLOR_3DB, linestyle=':', label=LABEL_3DB, linewidth=1.2)

# Ograniczenie dolne osi Y dla stabilnego rysowania linii pionowych
ymin_val = np.min(mag_db) - 3
ax.set_ylim(ymin_val, 2)

# Funkcja pomocnicza do rysowania linii pionowych bez psucia osi X
def draw_v_line(ax, x_val, color, text_label, offset_multiplier):
    # Rysowanie linii pionowej od spodu wykresu do poziomu -3dB
    ax.vlines(x=x_val, ymin=ymin_val, ymax=-3.0, color=color, linestyle='--', linewidth=1.0, alpha=0.7)
    # Dodanie czytelnego podpisu pionowego nad osią X, przesuniętego w bok żeby uniknąć nakładania
    ax.text(x_val * offset_multiplier, ymin_val + 0.5, text_label, 
            color=color, rotation=90, va='bottom', ha='center', fontsize=9,
            bbox=dict(boxstyle='round,pad=0.2', facecolor='white', edgecolor='none', alpha=0.8))

# 2. Linie pionowe z inteligentnym przesunięciem tekstu (mnożnik boczny)
draw_v_line(ax, f_3db_meas, COLOR_MEASURED, f"{f_3db_meas:.1f} MHz", 0.88)
draw_v_line(ax, f_3db_bessel, COLOR_BESSEL, f"{f_3db_bessel:.1f} MHz", 1.12)

# 3. Wykresy główne
ax.plot(freq_bessel_mhz, bessel_db, color=COLOR_BESSEL, linestyle='-', 
        label=f"{LABEL_BESSEL} ($f_{{-3\mathrm{{dB}}}}\!=\!{f_3db_bessel:.2f}$ MHz)", linewidth=2)

ax.plot(FREQ_DATA, mag_db, color=COLOR_MEASURED, linestyle='-', marker='o', markersize=5,
        label=f"{LABEL_MEASURED} ($f_{{-3\mathrm{{dB}}}}\!=\!{f_3db_meas:.2f}$ MHz)", linewidth=1.5)

# 4. ELEGANCKI TRÓJKĄT NACHYLENIA (Wizualizacja spadku w wolnej przestrzeni)
# Umiejscowiony w okolicy 30-45 MHz w dolnej strefie
tr_x1, tr_x2 = 30.0, 45.0
tr_y1 = -11.0
# Obliczenie punktu y2 na podstawie realnego nachylenia
tr_y2 = tr_y1 + measured_slope * (np.log10(tr_x2) - np.log10(tr_x1))

# Rysowanie trójkąta (boki: opadający, poziomy, pionowy)
ax.plot([tr_x1, tr_x2], [tr_y1, tr_y2], color='black', linewidth=1.5) # Przeciwprostokątna
ax.plot([tr_x1, tr_x2], [tr_y1, tr_y1], color='black', linestyle=':', linewidth=1.0) # Poziom
ax.plot([tr_x2, tr_x2], [tr_y1, tr_y2], color='black', linestyle=':', linewidth=1.0) # Pion

# Opisy do trójkąta nachylenia
ax.text(np.sqrt(tr_x1*tr_x2), tr_y1 + 0.5, "1 dec", ha='center', va='bottom', fontsize=8)
ax.text(tr_x2 * 1.05, (tr_y1 + tr_y2)/2, f"{measured_slope:.1f}\ndB/dec", ha='left', va='center', fontsize=8, weight='bold')

# --- Formatowanie Interfejsu ---
ax.set_xscale('log')
ax.set_xlabel(X_LABEL)
ax.set_ylabel(Y_LABEL)
ax.set_title(TITLE, pad=15)

# Stała podziałka osi X (zapobiega zlewaniu się napisów)
ax.set_xticks([0.1, 0.5, 1, 2, 5, 10, 20, 50])
ax.get_xaxis().set_major_formatter(plt.ScalarFormatter())

# Siatka i legenda
ax.grid(True, which="both", ls="-", alpha=GRID_OPACITY)
ax.legend(loc='lower left', frameon=True, fancybox=False, edgecolor='black', fontsize=9, shadow=False)

plt.tight_layout()

# Zapis do wybranego pliku PDF
if SAVE_TO_FILE:
    plt.savefig(FILE_NAME, bbox_inches='tight')
    print(f" Wykres [{TRYB_SONDY}] zapisany pomyślnie jako: {FILE_NAME}")

# plt.show()