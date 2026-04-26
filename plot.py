import sys
import json
import matplotlib.pyplot as plt
import matplotlib.gridspec as gridspec
import numpy as np

if len(sys.argv) < 2:
    print("Usage: python plot.py results.json")
    sys.exit(1)

with open(sys.argv[1], 'r', encoding='utf-8') as f:
    data = json.load(f)

experiments = data["experiments"]

def filter_data(exps, fixed: dict, x_key: str, y_key: str):
    """
    Фильтрует эксперименты по фиксированным параметрам.
    Возвращает отсортированные списки x и y для графика.
    """
    filtered = [
        e for e in exps
        if all(abs(e[k] - v) < 1e-9 if isinstance(v, float)
               else e[k] == v
               for k, v in fixed.items())
    ]
    filtered.sort(key=lambda e: e[x_key])
    x = [e[x_key]     for e in filtered]
    y = [e[y_key]     for e in filtered]
    return x, y


K_fixed = 3      # фиксированный K для графиков по N и P
N_fixed = 5      # фиксированный N для графиков по K и P
P_fixed = 0.3    # фиксированный P для графиков по K и N


fig = plt.figure(figsize=(16, 20))
fig.suptitle(
    'Моделирование парикмахерской\n'
    f't=15 мин/клиент, T=480 мин, 30 прогонов',
    fontsize=14, fontweight='bold', y=0.98
)

gs = gridspec.GridSpec(3, 2, figure=fig, hspace=0.4, wspace=0.35)

# Цвета для линий по P
colors_P = {0.1: '#2196F3', 0.2: '#4CAF50', 0.3: '#FF9800',
            0.4: '#E91E63', 0.5: '#9C27B0'}

# ── График 1: Q от K при разных P (N фиксирован) ──────────────
ax1 = fig.add_subplot(gs[0, 0])
for P in [0.1, 0.2, 0.3, 0.4, 0.5]:
    x, y = filter_data(experiments,
                       fixed={'N': N_fixed, 'P': P},
                       x_key='K', y_key='Q_avg')
    ax1.plot(x, y, marker='o', label=f'P={P}',
             color=colors_P[P], linewidth=2)

ax1.set_title(f'Обслужено Q от числа мастеров K\n(N={N_fixed})')
ax1.set_xlabel('Число мастеров K')
ax1.set_ylabel('Среднее число обслуженных Q')
ax1.legend(fontsize=8)
ax1.grid(True, alpha=0.3)
ax1.set_xticks([1, 2, 3, 4, 5])

# ── График 2: Q от N при разных P (K фиксирован) ──────────────
ax2 = fig.add_subplot(gs[0, 1])
for P in [0.1, 0.2, 0.3, 0.4, 0.5]:
    x, y = filter_data(experiments,
                       fixed={'K': K_fixed, 'P': P},
                       x_key='N', y_key='Q_avg')
    ax2.plot(x, y, marker='o', label=f'P={P}',
             color=colors_P[P], linewidth=2)

ax2.set_title(f'Обслужено Q от размера очереди N\n(K={K_fixed})')
ax2.set_xlabel('Размер очереди N')
ax2.set_ylabel('Среднее число обслуженных Q')
ax2.legend(fontsize=8)
ax2.grid(True, alpha=0.3)

# ── График 3: Q от P при разных K (N фиксирован) ──────────────
ax3 = fig.add_subplot(gs[1, 0])
colors_K = {1: '#F44336', 2: '#FF9800', 3: '#4CAF50',
            4: '#2196F3', 5: '#9C27B0'}
for K in [1, 2, 3, 4, 5]:
    x, y = filter_data(experiments,
                       fixed={'K': K, 'N': N_fixed},
                       x_key='P', y_key='Q_avg')
    ax3.plot(x, y, marker='s', label=f'K={K}',
             color=colors_K[K], linewidth=2)

ax3.set_title(f'Обслужено Q от интенсивности P\n(N={N_fixed})')
ax3.set_xlabel('Вероятность прихода P')
ax3.set_ylabel('Среднее число обслуженных Q')
ax3.legend(fontsize=8)
ax3.grid(True, alpha=0.3)

# ── График 4: Загрузка rho от K при разных P ──────────────────
ax4 = fig.add_subplot(gs[1, 1])
for P in [0.1, 0.2, 0.3, 0.4, 0.5]:
    x, y = filter_data(experiments,
                       fixed={'N': N_fixed, 'P': P},
                       x_key='K', y_key='rho_avg')
    ax4.plot(x, y, marker='o', label=f'P={P}',
             color=colors_P[P], linewidth=2)

ax4.set_title(f'Загрузка мастеров ρ от K\n(N={N_fixed})')
ax4.set_xlabel('Число мастеров K')
ax4.set_ylabel('Средняя загрузка ρ')
ax4.legend(fontsize=8)
ax4.grid(True, alpha=0.3)
ax4.set_ylim(0, 1.05)
ax4.axhline(y=1.0, color='red', linestyle='--',
            alpha=0.5, label='100% загрузка')
ax4.set_xticks([1, 2, 3, 4, 5])

# ── График 5: Средняя длина очереди L от N ────────────────────
ax5 = fig.add_subplot(gs[2, 0])
for P in [0.1, 0.2, 0.3, 0.4, 0.5]:
    x, y = filter_data(experiments,
                       fixed={'K': K_fixed, 'P': P},
                       x_key='N', y_key='L_avg')
    ax5.plot(x, y, marker='o', label=f'P={P}',
             color=colors_P[P], linewidth=2)

ax5.set_title(f'Средняя длина очереди L от N\n(K={K_fixed})')
ax5.set_xlabel('Размер очереди N')
ax5.set_ylabel('Средняя длина очереди L')
ax5.legend(fontsize=8)
ax5.grid(True, alpha=0.3)

# ── График 6: Доля потерь от N при разных K ───────────────────
ax6 = fig.add_subplot(gs[2, 1])
for K in [1, 2, 3, 4, 5]:
    x_raw, Q_raw = filter_data(experiments,
                                fixed={'K': K, 'P': P_fixed},
                                x_key='N', y_key='Q_avg')
    _, Ql_raw    = filter_data(experiments,
                                fixed={'K': K, 'P': P_fixed},
                                x_key='N', y_key='Qloss_avg')

    # Доля потерь = Qloss / (Q + Qloss)
    loss_ratio = []
    for q, ql in zip(Q_raw, Ql_raw):
        total = q + ql
        loss_ratio.append(ql / total if total > 0 else 0)

    ax6.plot(x_raw, loss_ratio, marker='s', label=f'K={K}',
             color=colors_K[K], linewidth=2)

ax6.set_title(f'Доля потерь Qloss/(Q+Qloss) от N\n(P={P_fixed})')
ax6.set_xlabel('Размер очереди N')
ax6.set_ylabel('Доля потерянных клиентов')
ax6.legend(fontsize=8)
ax6.grid(True, alpha=0.3)
ax6.yaxis.set_major_formatter(
    plt.FuncFormatter(lambda v, _: f'{v:.0%}')
)


plt.savefig('barbershop_results.png', dpi=150,
            bbox_inches='tight', facecolor='white')
print("Chart saved: barbershop_results.png")
plt.show()