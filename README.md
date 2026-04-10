# Ekaterina Bazyleva – Portfolio

Applied Mathematics & CS student. Skoltech AI Robotics applicant.

## Repository structure

### Embedded systems (`embedded/`)

| Project | What it is |
|--------|------------|
| **`stm32f407-led-spi-pwm-uart`** | STM32F407 (Cube HAL): **TIM4 PWM**, **USART2 + DMA**, **SPI1**, GPIO button. User code drives LED patterns (`LightUpTogether`, sequential, blinking) and UART/SPI plumbing. |
| **`stm32f407-led-pwm-uart`** | Same board and idea, **without SPI** — PWM + UART/DMA + button-driven LED logic. Lighter variant for comparison or bring-up. |

---

### C++ (`cpp_projects/`)

#### `cpp-transport-catalogue/`

**Transport catalogue:** JSON in/out, in-memory stops/routes/buses, graph **shortest-path** routing, **SVG** map rendering, JSON request handler. Custom JSON layer; I/O separated from core logic.

#### `cpp-spreadsheet/`

**Spreadsheet-style engine:** cell grid, **ANTLR**-parsed formulas (`Formula.g4` → AST), evaluation and cell dependencies, CMake + tests. Touches cycles, evaluation order, parse/eval pipeline.

#### `parallel_computing/`

Numerical and algorithmic work with **OpenMP** and **MPI**:

| Location | Content |
|----------|---------|
| Root `.cpp` files | **OpenMP**: parallel **quicksort**, **sort** experiments, **LU** decomposition (linear system + benchmarks). |
| `gauss_seidel_openmp_2d/` | **Gauss–Seidel** in 2D, OpenMP-parallelized. |
| `mpi_distributed_sum/` | **MPI**: distributed array sum, **Gauss–Seidel** 1D/2D, vector operations; Visual Studio project layout. |

*Angle:* OpenMP vs MPI, scaling, iterative PDE-style kernels.

---

### Machine learning (`ml_projects/`)

Notebooks and scripts sit **directly** under `ml_projects/` (flat layout).

| File | Summary |
|------|---------|
| `water_potability_neural_network.ipynb` | Tabular features → **Keras** feedforward net, binary classification (potability). |
| `fuzzy_logic_cyber_risk_assessment.ipynb` | **scikit-fuzzy**: fuzzy rules / membership functions for risk-style assessment. |
| `multiclass_classification.ipynb` | Multiclass setup (e.g. Iris), **logistic regression**, metrics, boundaries. |
| `sales_forecasting.ipynb` | Retail-style **demand forecasting**: `statsmodels` (e.g. Holt–Winters), tree models, blends, **RMSE** comparison. |
| `customer_segmentation_clusters.ipynb` | **KMeans** on **RFM**-style features, **StandardScaler**, silhouette / elbow ideas. |
| `cats_dogs_image_recognition.py` | **TensorFlow**: **EfficientNetB0** transfer learning, two-phase training, `tf.data`, metrics. |

#### `age-gender_detection/`

| Path | Role |
|------|------|
| **`age-and-gender-detection-ready-model.ipynb`** | Trains a **multi-output CNN** on **UTKFace** (age regression + gender classification), Keras **Functional API**, saves a joint model. |
| **`age-gender-telegram-bot/`** | Loads **`.keras`** age/gender models, **python-telegram-bot**, image preprocessing, `.env` for `TELEGRAM_TOKEN`. |

---
