# Лабораторна робота №3 — ROS 2

Організація задач робота та інтеграція цифрових контролерів у ROS 2.

## 1. Збірка (Windows, PowerShell)

Розпакувати ZIP, відкрити папку `ros2_lab3` у VS Code, запустити Docker Desktop.
У терміналі PowerShell у цій папці:

```powershell
docker build -t ros2-lab3 .
docker run -it --rm --name ros2-lab3 -v "${PWD}:/ros2_lab3" ros2-lab3
```

У контейнері:

```bash
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install --executor sequential
source install/setup.bash
```

## 2. Завдання 3.1 — SMACC2 та BehaviorTree.CPP

Типовий сценарій: відсутні подушки та простирадла; плями зникають після двох спроб; зимова ковдра. FSM працює до Ctrl+C після повідомлення RESULT.

```bash
ros2 run lab3_robot hotel_fsm
```

Після RESULT натиснути Ctrl+C і виконати:

```bash
ros2 run lab3_robot hotel_bt
```

Невдала чистка (потрібно 4 спроби, дозволено лише 3):

```bash
HOTEL_CLEAN_ATTEMPTS=4 ros2 run lab3_robot hotel_fsm
# Ctrl+C після RESULT
HOTEL_CLEAN_ATTEMPTS=4 ros2 run lab3_robot hotel_bt
```

Літній сценарій, усі речі на місці, ліжко чисте:

```bash
HOTEL_SEASON=summer HOTEL_SUPPLIES=1 HOTEL_CLEAN_ATTEMPTS=0 ros2 run lab3_robot hotel_fsm
# Ctrl+C після RESULT
HOTEL_SEASON=summer HOTEL_SUPPLIES=1 HOTEL_CLEAN_ATTEMPTS=0 ros2 run lab3_robot hotel_bt
```

Код моделює результати дій, не керує реальними приводами. FSM використовує стани та події SMACC2, BT — Sequence, Fallback, RetryUntilSuccessful та XML. Обидва використовують спільну модель кімнати. Дії миттєві, оскільки це симуляція. Значення 4 означає, що в межах трьох спроб плями не зникають.

## 3. Завдання 3.2 — П-регулятор

```bash
ros2 run lab3_robot p_controller
python3 src/lab3_robot/scripts/plot_results.py
cat results/summary.csv
```

Графіки PNG і дані CSV з'являться в папці `results` у Windows. `comparison.png` — основне порівняння трьох режимів. `gain_sweep.png`, `period_sweep.png`, `delay_sweep.png` — вплив параметрів. `combined_sweep.png` — додатковий випадок, у якому одночасно змінено період та затримку, оскільки затримки моделюються цілим числом кроків.

Параметри: Kp=5, T=0.05 с, amax=0.5 рад/с², ціль 0.05 рад, тривалість 12 с. Команда регулятора інтерпретується як бажана швидкість, прискорення обмежене, координата інтегрується методом трапецій. Затримки реалізовані FIFO-чергами. Предиктор: x_pred=x_meas+v_meas*(actuation+feedback), e=target-x_pred (у методичці друге розкриття дужок має суперечливий знак). Моделювання виконується швидше реального часу. `tail_range_rad` — розмах координати за останню чверть симуляції, а не доказ нескінченних автоколивань.

## 4. Життєвий цикл ros2_control

У першому терміналі контейнера:

```bash
ros2 launch lab3_robot control_demo.launch.py
```

Не закривати цей термінал. Відкрити другий PowerShell у VS Code:

```powershell
docker exec -it ros2-lab3 bash
```

У другому терміналі контейнера:

```bash
source /opt/ros/jazzy/setup.bash
source /ros2_lab3/install/setup.bash
ros2 control list_controllers
ros2 control set_controller_state joint_controller inactive
ros2 control set_controller_state backup_controller active
ros2 control list_controllers
ros2 topic pub --once /backup_controller/commands std_msgs/msg/Float64MultiArray '{data: [0.05]}'
ros2 topic echo /joint_states --once
ros2 control set_controller_state backup_controller inactive
ros2 control set_controller_state joint_controller active
ros2 control list_controllers
```

Це окрема демонстрація справжнього ControllerManager з mock hardware (GenericSystem), не фізична модель П-регулятора. Контролери використовують один командний інтерфейс, тому активуються почергово. Після перевірки Ctrl+C у першому терміналі.

## 5. Скріншоти для звіту

- Успішна збірка Docker та colcon.
- Вивід FSM та BT для успішного і невдалого сценарію (і літній сценарій за можливості).
- Вивід p_controller і графіки з `results`.
- `ros2 control list_controllers` до і після перемикання та `/joint_states`.

## Джерела API

- https://smacc2.robosoft.ai/tutorials/tutorial-1-first-state-machine/
- https://smacc2.robosoft.ai/tutorials/tutorial-8-events-state-reactors/
- https://github.com/BehaviorTree/BehaviorTree.CPP
- https://control.ros.org/jazzy/doc/ros2_control/ros2controlcli/doc/userdoc.html
- https://control.ros.org/jazzy/doc/ros2_control/controller_manager/doc/userdoc.html

ROS 2 Jazzy обрано через підтримку SMACC2. Повну збірку й запуск ROS 2 потрібно перевірити в Docker на комп'ютері користувача.

Окремо перевірені моделі C++ (без ROS 2): `g++ -std=c++17 -I src/lab3_robot/include tests/model_test.cpp -o /tmp/model_test && /tmp/model_test`. Перевіряються ліміт спроб, збіжність та обмеження прискорення. Повна інтеграційна перевірка ROS 2 не виконувалася.
