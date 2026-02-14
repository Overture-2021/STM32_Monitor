import re
from pathlib import Path
from typing import Optional

import matplotlib.pyplot as plt

AVERAGED_PATTERN = re.compile(
    r"Averaged X : ([\-0-9.]+); Averaged Y : ([\-0-9.]+); Averaged Z : ([\-0-9.]+);"
)
ACCEL_MAG_PATTERN = re.compile(r"Acceleration vector magnitude : ([\-0-9.]+);")
GYRO_MAG_PATTERN = re.compile(r"Gyroscope vector magnitude : ([\-0-9.]+);")
FALL_PATTERN = re.compile(r"Fall detected : ([\-0-9.]+);")
ACCEL_HEADER = "Moving Average Filtered accelerometer readings"
GYRO_HEADER = "Gyroscope sensor readings"


def read_log_lines(log_path: Path) -> list[str]:
    """Read log file with a UTF-8 first attempt and fallback encoding."""
    try:
        return log_path.read_text(encoding="utf-8").splitlines()
    except UnicodeDecodeError:
        return log_path.read_text(encoding="latin-1").splitlines()


def parse_teraterm_log(
    log_path: Path,
) -> tuple[list[tuple[float, float, float]], list[tuple[float, float, float]], list[float], list[float], list[float]]:
    accel_values: list[tuple[float, float, float]] = []
    gyro_values: list[tuple[float, float, float]] = []
    accel_magnitude_values: list[float] = []
    gyro_magnitude_values: list[float] = []
    fall_values: list[float] = []

    expected_sensor: Optional[str] = None
    for line in read_log_lines(log_path):
        if ACCEL_HEADER in line:
            expected_sensor = "accel"
            continue

        if GYRO_HEADER in line:
            expected_sensor = "gyro"
            continue

        accel_mag_match = ACCEL_MAG_PATTERN.search(line)
        if accel_mag_match:
            accel_magnitude_values.append(float(accel_mag_match.group(1)))
            continue

        gyro_mag_match = GYRO_MAG_PATTERN.search(line)
        if gyro_mag_match:
            gyro_magnitude_values.append(float(gyro_mag_match.group(1)))
            continue

        fall_match = FALL_PATTERN.search(line)
        if fall_match:
            fall_values.append(float(fall_match.group(1)))
            continue

        match = AVERAGED_PATTERN.search(line)
        if not match or expected_sensor is None:
            continue

        values = (float(match.group(1)), float(match.group(2)), float(match.group(3)))
        if expected_sensor == "accel":
            accel_values.append(values)
        else:
            gyro_values.append(values)

        expected_sensor = None

    return accel_values, gyro_values, accel_magnitude_values, gyro_magnitude_values, fall_values


def plot_sensor_series(
    accel_values: list[tuple[float, float, float]],
    gyro_values: list[tuple[float, float, float]],
    accel_magnitude_values: list[float],
    gyro_magnitude_values: list[float],
    fall_values: list[float],
) -> None:
    if not accel_values and not gyro_values:
        raise ValueError("No accelerometer or gyroscope samples found in teraterm.log")

    fig, axes = plt.subplots(3, 3, figsize=(16, 9), sharex=False)

    accel_x = [v[0] for v in accel_values]
    accel_y = [v[1] for v in accel_values]
    accel_z = [v[2] for v in accel_values]
    gyro_x = [v[0] for v in gyro_values]
    gyro_y = [v[1] for v in gyro_values]
    gyro_z = [v[2] for v in gyro_values]

    axes[0, 0].plot(accel_x)
    axes[0, 0].set_title("Accelerometer X")
    axes[0, 1].plot(accel_y)
    axes[0, 1].set_title("Accelerometer Y")
    axes[0, 2].plot(accel_z)
    axes[0, 2].set_title("Accelerometer Z")

    axes[1, 0].plot(gyro_x)
    axes[1, 0].set_title("Gyroscope X")
    axes[1, 1].plot(gyro_y)
    axes[1, 1].set_title("Gyroscope Y")
    axes[1, 2].plot(gyro_z)
    axes[1, 2].set_title("Gyroscope Z")

    axes[2, 0].plot(accel_magnitude_values)
    axes[2, 0].set_title("Accelerometer |a|")
    axes[2, 1].plot(gyro_magnitude_values)
    axes[2, 1].set_title("Gyroscope |g|")
    axes[2, 2].step(range(len(fall_values)), fall_values, where="mid")
    axes[2, 2].set_title("Fall detected")

    for row in axes:
        for ax in row:
            ax.set_xlabel("Sample")
            ax.set_ylabel("Value")
            ax.grid(True, alpha=0.3)

    plt.tight_layout()
    plt.savefig("sensor_plot_falling.png", dpi=150)
    plt.show()


if __name__ == "__main__":
    log_file = Path("teraterm.log")
    accel, gyro, accel_mag, gyro_mag, fall = parse_teraterm_log(log_file)
    print(
        f"Parsed {len(accel)} accelerometer samples, {len(gyro)} gyroscope samples, "
        f"{len(accel_mag)} acceleration magnitudes, {len(gyro_mag)} gyroscope magnitudes, "
        f"and {len(fall)} fall samples."
    )
    plot_sensor_series(accel, gyro, accel_mag, gyro_mag, fall)
