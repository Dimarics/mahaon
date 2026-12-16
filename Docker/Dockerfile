FROM ubuntu:22.04
# AS builder

# Установка вспомогательных инструментов и добавление репозитория ROS 2
RUN apt-get update && apt-get install -y curl gnupg lsb-release \
    && curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg \
    && echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(lsb_release -cs) main" | tee /etc/apt/sources.list.d/ros2.list > /dev/null

# Подавить интерактивный режим
ENV DEBIAN_FRONTEND=noninteractive

# Установка инструментов для сборки
# тяжёлые: libopencv-highgui-dev, libboost-dev
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    libeigen3-dev \
    libopencv-core-dev \
    libopencv-imgproc-dev \
    libopencv-highgui-dev \
    libboost-dev \
    ros-humble-ros-core \
    ros-humble-nav2-msgs \
    && rm -rf /var/lib/apt/lists/*

# Копирование файлов проекта
COPY . /src

# Сборка YDLidar-SDK
RUN cmake -S /src/YDLidar-SDK -B /build/ydlidar_sdk \
    -DBUILD_TEST=OFF \
    -DBUILD_EXAMPLES=OFF \
    -DBUILD_CSHARP=OFF \
    -DBUILD_SHARED_LIBS=OFF \
    && cmake --build /build/ydlidar_sdk && cmake --install /build/ydlidar_sdk

# Сборка csm_eigen
RUN cmake -S /src/csm_eigen -B /build/csm_eigen && cmake --build /build/csm_eigen && cmake --install /build/csm_eigen

# cmake -S /src/mahaon_ros2 -B /build/mahaon_ros2 -DCMAKE_INSTALL_PREFIX=/install/mahaon_ros2

# # Базовый образ должен соответствовать версии ROS 2 (Humble -> Ubuntu 22.04)
# FROM ubuntu:22.04

# # Настройка локали
# # RUN apt-get update && apt-get install -y locales \
# #     && locale-gen en_US en_US.UTF-8 \
# #     && update-locale LC_ALL=en_US.UTF-8 LANG=en_US.UTF-8
# ENV LANG=en_US.UTF-8

# # Установка вспомогательных инструментов и добавление репозитория ROS 2
# RUN apt-get update && apt-get install -y curl gnupg lsb-release \
#     && curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg \
#     && echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(lsb_release -cs) main" | tee /etc/apt/sources.list.d/ros2.list > /dev/null

# # Установка минимального пакета ROS 2 (только базовые коммуникационные библиотеки и инструменты командной строки)
# RUN apt-get update && apt-get install -y --no-install-recommends \
#     ros-humble-ros-core
#     # && rm -rf /var/lib/apt/lists/*

# # Настройка переменных окружения (source выполняется автоматически при запуске контейнера)
# ENV ROS_DISTRO=humble
# # Обратите внимание: в минимальном образе обычно не настраивают bashrc, source выполняется вручную или через entrypoint
# # Если нужно автоматически source при каждом запуске, можно добавить в .bashrc
# RUN echo "source /opt/ros/humble/setup.bash" >> /root/.bashrc

CMD ["bash"]