import matplotlib.pyplot as plt
import numpy as np

# =============================================================================
# 1. DANE WEJŚCIOWE I KONFIGURACJA (ŁATWA EDYCJA)
# =============================================================================

# Surowe dane pomiarowe
RAW_DATA = [
    (-5.0, -4.53553), (-4.9, -4.5347), (-4.8, -4.53227), (-4.7, -4.52867), (-4.6, -4.52222),
    (-4.5, -4.42958), (-4.4, -4.3132), (-4.3, -4.19899), (-4.2, -4.08612), (-4.1, -3.96935),
    (-4.0, -3.85412), (-3.8, -3.6233), (-3.6, -3.39445), (-3.4, -3.16557), (-3.2, -2.94453),
    (-3.0, -2.7164), (-2.8, -2.49055), (-2.6, -2.26642), (-2.4, -2.03532), (-2.0, -1.58585),
    (-1.5, -1.0174), (-1.0, -0.443934), (-0.5, 0.126254), (0.0, 0.69003), (0.5, 1.25494),
    (1.0, 1.81782), (1.5, 2.38823), (2.0, 2.95377), (2.5, 3.51804), (3.0, 4.09637),
    (3.1, 4.20716), (3.2, 4.31955), (3.3, 4.41592), (3.4, 4.41806), (3.5, 4.4201),
    (3.6, 4.42005), (3.8, 4.42075), (4.0, 4.42186), (4.2, 4.42109), (4.4, 4.42103),
    (4.5, 4.42181), (4.6, 4.42109), (4.8, 4.42102), (5.0, 4.42166)
]

# Zakresy używane do wyliczeń matematycznych
LIN_MIN, LIN_MAX = -4.0, 3.0    # Zakres zachowania liniowego
SAT_MIN_LIMIT = -4.6            # Limit dla nasycenia ujemnego
SAT_MAX_LIMIT = 3.4             # Limit dla nasycenia dodatniego

# Etykiety tekstowe (LaTeX-ready)
X_LABEL = r'Napięcie zadane (nastawa) $V_{\mathrm{set}}$ [V]'
Y_LABEL = r'Rzeczywiste napięcie wyjściowe $V_{\mathrm{out}}$ [V]'
TITLE = 'Charakterystyka przejściowa układu offsetu'
LABEL_MEASURED = 'Punkty pomiarowe'
LABEL_FIT = 'Regresja w obszarze liniowym'
LABEL_SAT = 'Poziomy nasycenia'

# Style wizualne
COLOR_POINTS = '#1f77b4'        # Głęboki niebieski dla pomiarów
COLOR_FIT = '#d62728'           # Czerwony dla linii prostej
COLOR_SAT = '#7f7f7f'           # Neutralny szary dla linii nasycenia
GRID_OPACITY = 0.25
MARKER_SIZE = 12                # Zmniejszony rozmiar punktu (poprzednio 25)

SAVE_TO_FILE = True
FILE_NAME = 'charakterystyka_offsetu.pdf'

# =============================================================================
# 2. USTAWIENIA POD DOKUMENTY LATEX
# =============================================================================
plt.rcParams.update({
    "text.usetex": False,            
    "font.family": "serif",         
    "font.size": 11,                
    "axes.labelsize": 12,
    "axes.titlesize": 12,
    "xtick.labelsize": 10,
    "ytick.labelsize": 10,
    "figure.figsize": (7.5, 5.2),   
    "figure.dpi": 300
})

# =============================================================================
# 3. OBLICZENIA I REGRESJA
# =============================================================================
x_data = np.array([pt[0] for pt in RAW_DATA])
y_data = np.array([pt[1] for pt in RAW_DATA])

# --- Dopasowanie prostej w obszarze liniowym ---
idx_lin = (x_data >= LIN_MIN) & (x_data <= LIN_MAX)
slope, intercept = np.polyfit(x_data[idx_lin], y_data[idx_lin], 1)

# --- Wyznaczenie poziomów nasycenia (średnia z płaskich obszarów) ---
y_sat_neg = np.mean(y_data[x_data <= SAT_MIN_LIMIT])
y_sat_pos = np.mean(y_data[x_data >= SAT_MAX_LIMIT])

# --- Wyznaczenie rzeczywistego offsetu w zerze (z pomiaru) ---
idx_zero = np.abs(x_data - 0.0).argmin()
measured_zero_v = y_data[idx_zero]

# =============================================================================
# 4. RENDEROWANIE WYKRESU
# =============================================================================
fig, ax = plt.subplots()

# 1. Linie nasycenia (wypłaszczenia)
ax.axhline(y=y_sat_pos, color=COLOR_SAT, linestyle='--', linewidth=1.2)
ax.axhline(y=y_sat_neg, color=COLOR_SAT, linestyle='--', linewidth=1.2, label=LABEL_SAT)

# 2. Podpisy wartości nasycenia po prawej stronie wykresu
text_box_style = dict(boxstyle="round,pad=0.2", facecolor="white", edgecolor="none", alpha=0.7)

ax.text(5.3, y_sat_pos + 0.15, f'$V_{{\mathrm{{sat+}}}} = {y_sat_pos:.3f}$ V', 
        color=COLOR_SAT, ha='right', va='bottom', fontsize=9.5, bbox=text_box_style)

ax.text(5.3, y_sat_neg - 0.15, f'$V_{{\mathrm{{sat-}}}} = {y_sat_neg:.3f}$ V', 
        color=COLOR_SAT, ha='right', va='top', fontsize=9.5, bbox=text_box_style)

# 3. Ekstrapolowana linia idealnie liniowa
x_fit_line = np.linspace(LIN_MIN - 0.8, LIN_MAX + 0.8, 100)
y_fit_line = slope * x_fit_line + intercept
ax.plot(x_fit_line, y_fit_line, color=COLOR_FIT, linestyle=':', 
        label=f'{LABEL_FIT} ($k\!=\!{slope:.3f}$ V/V)', linewidth=1.5)

# 4. Realne punkty pomiarowe (zmniejszony marker)
ax.scatter(x_data, y_data, color=COLOR_POINTS, marker='o', s=MARKER_SIZE, zorder=4, label=LABEL_MEASURED)

# 5. Zaznaczenie i opis offsetu dla nastawy zera
ax.plot(0.0, measured_zero_v, marker='X', color='black', markersize=6, zorder=5)
ax.annotate(f'Offset w zerze:\n$\Delta V = +{measured_zero_v:.3f}$ V', 
            xy=(0.0, measured_zero_v), 
            xytext=(1.2, 0.4), 
            arrowprops=dict(arrowstyle="->", color='black', lw=1.0, connectionstyle="arc3,rad=-0.1"),
            bbox=dict(boxstyle="round,pad=0.3", facecolor="white", edgecolor="black", lw=0.8, alpha=0.9),
            fontsize=9.5)

# --- Estetyka i osie ---
ax.set_xlabel(X_LABEL)
ax.set_ylabel(Y_LABEL)
ax.set_title(TITLE, pad=15)

# Równe limity osi z ładnym zapasem
ax.set_xlim(-5.5, 5.5)
ax.set_ylim(-5.5, 5.5)

# Podziałka co 1 wolt
ax.set_xticks(np.arange(-5, 6, 1))
ax.set_yticks(np.arange(-5, 6, 1))

# Dodanie osi przechodzących przez (0,0)
ax.axhline(0, color='black', linewidth=0.6, alpha=0.5)
ax.axvline(0, color='black', linewidth=0.6, alpha=0.5)

# Konstrukcja siatki i legendy
ax.grid(True, which="both", ls="-", alpha=GRID_OPACITY)
ax.legend(loc='upper left', frameon=True, fancybox=False, edgecolor='black', fontsize=9.5)

plt.tight_layout()

# Zapis do wektorowego PDF pod LaTeX
if SAVE_TO_FILE:
    plt.savefig(FILE_NAME, bbox_inches='tight')
    print(f" Sukces! Wykres charakterystyki z etykietami nasycenia zapisany jako: {FILE_NAME}")

plt.show()