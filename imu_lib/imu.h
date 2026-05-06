#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <mutex>
#include <memory>

// ---- Kullanıcıya açık tek veri tipi ---------------------------------------

struct NavData {
    float  roll{}, pitch{}, yaw{};  // derece
    double lat{},  lon{};           // derece
    float  alt{};                   // metre (elipsoid üzeri)
    bool   gnssValid{};             // GNSS fix alındıysa true
};

// ---- Dahili tipler (imu.cpp / sensorworker tarafından kullanılır) ---------

struct ImuData {
    float    roll{}, pitch{}, yaw{};
    float    accX{}, accY{}, accZ{};
    float    gyrX{}, gyrY{}, gyrZ{};
    uint32_t packetCount{};
    bool     valid{};
};

struct GnssData {
    double  lat{}, lon{};
    float   alt{};
    float   hAcc{}, vAcc{};
    uint8_t fixType{};
    uint8_t numSV{};
    bool    valid{};
};

// ---------------------------------------------------------------------------

class SensorWorker;
class UdpWorker;

class Imu {
public:
    Imu();
    ~Imu();

    // ---- Kontrol ----------------------------------------------------------
    void start   (const std::string &portName);
    void stop    ();
    void startUdp(const std::string &targetIp, uint16_t port);
    void stopUdp ();

    // ---- Tümü bir arada ---------------------------------------------------
    NavData readNav() const;

    // ---- IMU ayrı ayrı ----------------------------------------------------
    float roll()  const;
    float pitch() const;
    float yaw()   const;

    // ---- GNSS ayrı ayrı ---------------------------------------------------
    double lat() const;
    double lon() const;
    float  alt() const;

    // ---- Callback'ler -----------------------------------------------------
    void onNavData  (std::function<void(NavData)>      cb);
    void onConnected(std::function<void()>              cb);
    void onError    (std::function<void(std::string)>  cb);

private:
    void storeImuData (ImuData  d);
    void storeGnssData(GnssData g);

    std::unique_ptr<SensorWorker> m_sensor;
    std::unique_ptr<UdpWorker>    m_udp;

    std::thread m_sensorThread;
    std::thread m_udpThread;

    ImuData            m_imuData;
    GnssData           m_gnssData;
    mutable std::mutex m_imuMutex;
    mutable std::mutex m_gnssMutex;

    std::function<void(NavData)>      m_navCb;
    std::function<void()>             m_connectedCb;
    std::function<void(std::string)>  m_errorCb;
};
