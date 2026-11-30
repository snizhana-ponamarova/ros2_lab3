FROM ros:jazzy-ros-base
SHELL ["/bin/bash", "-c"]
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential python3-colcon-common-extensions python3-matplotlib \
    libboost-thread-dev \
    ros-jazzy-smacc2 ros-jazzy-behaviortree-cpp \
    ros-jazzy-ros2-control ros-jazzy-ros2-controllers \
    ros-jazzy-robot-state-publisher && rm -rf /var/lib/apt/lists/*
WORKDIR /ros2_lab3
CMD ["bash"]
