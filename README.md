# Fire-Extinguishing Maze Robot

An autonomous robot that follows a line maze, finds a lit candle and puts it out with a wet sponge on a servo arm. Built with a small team in Columbia University's SHAPE program in summer 2025.

![Maze robot](images/firemaze.jpg)

![Robot](images/car1.jpg)

![Robot, second view](images/car2.jpg)

![Robot, third view](images/car3.jpg)

## Code
- `SHAPECARv11/`: final version
- `earlier-versions/`: how the code developed, from basic line following to flame handling
- `tests/`: sketches for single parts, such as the line sensors, flame sensor and servo

## How it works
1. Three line sensors keep the robot on the track. At a junction it checks left first, then sweeps right until it finds a line.
2. If the flame sensor detects the candle, the robot turns toward it and drives closer.
3. Once close enough, the servo swings the sponge until the sensor stops reading a flame.

## Hardware
Arduino Uno with a motor shield, 2x 130 DC motors, 3-channel IR line sensor, IR flame sensor, 9g servo

| Part | Pin |
|---|---|
| IN1, IN2, IN3, IN4 | 7, 8, 9, 11 |
| ENA, ENB, STBY | 5, 6, 3 |
| Line sensors: left, center, right | A2, A1, A0 |
| Flame sensor, servo | A5, 10 |

Part of [my portfolio](https://marshyb01.github.io/).
