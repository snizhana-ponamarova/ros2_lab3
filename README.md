# Лабораторна робота №3 — ROS 2

**Тема:** Організація задач робота та інтеграція цифрових контролерів у ROS 2.

Проєкт реалізує логіку сервісного робота для прибирання номерів готелю на основі скінченного автомата (FSM) та дерева поведінки (BT), моделювання пропорційного регулятора з компенсацією часових затримок і керування станами контролерів за допомогою `ros2_control`.

## Технології

- ROS 2 Jazzy
- C++17, CMake, colcon
- SMACC2, Boost.Thread
- BehaviorTree.CPP
- ros2_control, ros2_controllers
- Python 3, Matplotlib
- Docker

## Структура проєкту

```text
ros2_lab3/
├── src/lab3_robot/
│   ├── src/
│   │   ├── hotel_fsm.cpp
│   │   ├── hotel_bt.cpp
│   │   └── p_controller.cpp
│   ├── include/lab3_robot/
│   │   ├── hotel.hpp
│   │   └── regulator.hpp
│   ├── config/
│   │   ├── hotel_tree.xml
│   │   ├── controllers.yaml
│   │   └── robot.urdf
│   ├── launch/control_demo.launch.py
│   ├── scripts/plot_results.py
│   ├── CMakeLists.txt
│   └── package.xml
├── tests/model_test.cpp
├── results/
├── Dockerfile
└── README.md
```

## Координація задач робота (3.1)

Вузол `hotel_fsm` реалізує скінченний автомат SMACC2 зі станами перевірки та поповнення запасів, перевірки й очищення ліжка, заміни білизни та ковдри, а також станами успішного і невдалого завершення.

Вузол `hotel_bt` реалізує аналогічну логіку за допомогою BehaviorTree.CPP. Структура дерева визначена у `hotel_tree.xml` з використанням `Sequence`, `Fallback` та `RetryUntilSuccessful`.

Обидві реалізації використовують спільну модель кімнати `HotelRoom`. Кількість спроб очищення обмежена трьома. Тип ковдри залежить від сезону. Дії робота моделюються програмно.

### Параметри сценаріїв

| Змінна середовища | Значення | За замовчуванням |
| --- | --- | --- |
| `HOTEL_SEASON` | winter, spring, summer, autumn | winter |
| `HOTEL_SUPPLIES` | 0 — запаси відсутні; 1 — наявні | 0 |
| `HOTEL_CLEAN_ATTEMPTS` | 0–4; 0 — чисте ліжко, 4 — очищення неуспішне за три спроби | 2 |

### Результати тестування

| Сценарій | SMACC2 | BehaviorTree.CPP | Спроб очищення |
| --- | --- | --- | ---: |
| Зима, відсутні запаси, забруднене ліжко | SUCCESS | SUCCESS | 2 |
| Плями залишаються після трьох спроб | FAILURE | FAILURE | 3 |
| Літо, наявні запаси, чисте ліжко | SUCCESS | SUCCESS | 0 |

FSM описує переходи між станами явно, тоді як BT забезпечує компактніше представлення послідовностей, альтернатив і повторних спроб.

## Пропорційний регулятор (3.2)

Вузол `p_controller` моделює керування положенням суглоба. Команда регулятора задає бажану швидкість, а прискорення та гальмування обмежуються. Затримки активації і зворотного зв’язку реалізовано через FIFO-черги. Для компенсації використано лінійний предиктор положення:

```text
x_pred = x_meas + v_meas * (t_actuation + t_feedback)
e = x_target - x_pred
u = Kp * e
```

Базові параметри: Kp = 5, T = 50 мс, максимальне прискорення — 0,5 рад/с², цільове положення — 0,05 рад, затримка активації — 100 мс, затримка зворотного зв’язку — 50 мс. Тривалість моделювання — 12 с.

| Режим | Перерегулювання |
| --- | ---: |
| Без затримок | 0% |
| Із затримками | 60% |
| Із компенсацією | 15,47% |

Додатково досліджено вплив коефіцієнта підсилення, періоду квантування та сумарної затримки. За Kp = 8 та сумарної затримки 250 мс (в окремих сценаріях) спостерігається зростання амплітуди коливань. За одночасної зміни T до 100 мс і затримки до 200 мс отримано незатухаючі коливання на інтервалі моделювання.

Результати зберігаються у `results/` у форматах CSV та PNG. Файл `summary.csv` містить підсумкові показники, а `comparison.png` — порівняння трьох основних режимів. Окремі графіки відображають вплив параметрів регулятора.

## Керування контролерами

Конфігурація `ros2_control` використовує віртуальне обладнання `mock_components/GenericSystem` та три контролери:

- `joint_state_broadcaster` — публікація стану суглоба;
- `joint_controller` — основний контролер;
- `backup_controller` — резервний контролер.

Основний і резервний контролери використовують один командний інтерфейс, тому активуються почергово. Перемикання між станами `active` та `inactive` перевірено через ROS 2 CLI. Демонстрація ros2_control є окремою від чисельної моделі П-регулятора.

## Збирання та запуск

Docker (PowerShell):

```powershell
docker build -t ros2-lab3 .
docker run -it --name ros2-lab3 -v "${PWD}:/ros2_lab3" ros2-lab3
```

Збирання робочого простору в контейнері:

```bash
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install --executor sequential
source install/setup.bash
```

Запуск вузлів координації (окремі запуски; FSM зупиняється через Ctrl+C):

```bash
ros2 run lab3_robot hotel_fsm
ros2 run lab3_robot hotel_bt
```

Моделювання та побудова графіків:

```bash
ros2 run lab3_robot p_controller
python3 src/lab3_robot/scripts/plot_results.py
```

Запуск ControllerManager:

```bash
ros2 launch lab3_robot control_demo.launch.py
```

Перемикання контролерів в іншому терміналі контейнера з підключеним середовищем ROS 2:

```bash
ros2 control list_controllers
ros2 control set_controller_state joint_controller inactive
ros2 control set_controller_state backup_controller active
ros2 control list_controllers
ros2 control set_controller_state backup_controller inactive
ros2 control set_controller_state joint_controller active
ros2 control list_controllers
```

## Документація

- [ROS 2 Jazzy](https://docs.ros.org/en/jazzy/)
- [SMACC2](https://smacc2.robosoft.ai/)
- [BehaviorTree.CPP](https://github.com/BehaviorTree/BehaviorTree.CPP)
- [ros2_control](https://control.ros.org/jazzy/)
