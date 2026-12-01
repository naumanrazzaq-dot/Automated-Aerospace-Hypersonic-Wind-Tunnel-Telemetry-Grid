#include <iostream>
#include <string>
#include <iomanip>
#include <exception>

using namespace std;

class AerodynamicStallException : public exception {
private:
    string alertMessage;

public:
    AerodynamicStallException(string msg) : alertMessage(msg) {}

    const char* what() const noexcept override {
        return alertMessage.c_str();
    }
};

template <typename T>
class TelemetryBuffer {
private:
    T readings[3];
    int count;

public:
    TelemetryBuffer() : count(0) {}

    void logReading(T value) {
        if (count < 3) {
            readings[count++] = value;
        }
    }

    T getPeakReading() const {
        T peak = readings[0];
        for (int i = 1; i < count; i++) {
            if (readings[i] > peak) {
                peak = readings[i];
            }
        }
        return peak;
    }
};

class MachCompressorArray {
private:
    int stageCount;
    double plenumPressureKPa;

public:
    MachCompressorArray(int stages, double pressure)
        : stageCount(stages), plenumPressureKPa(pressure) {}

    void verifyAirflow() const {
        if (plenumPressureKPa < 150.0) {
            throw AerodynamicStallException("FLOW SEPARATION ALERT: Plenum pressure dropped below 150 kPa.");
        }
        cout << "Compressor Array (" << stageCount << " stages) pressurized at "
             << fixed << setprecision(1) << plenumPressureKPa << " kPa." << endl;
    }
};

class WindTunnelAsset {
protected:
    string tunnelID;
    bool testActive;

public:
    static int activeTunnels;

    WindTunnelAsset(string id) : tunnelID(id), testActive(true) {
        activeTunnels++;
    }

    virtual ~WindTunnelAsset() {
        activeTunnels--;
    }

    virtual void runAerodynamicTest() = 0;

    friend ostream& operator<<(ostream& out, const WindTunnelAsset& asset) {
        out << "[Tunnel: " << asset.tunnelID << " | Flow: " << (asset.testActive ? "SUPERSONIC" : "IDLE") << "]";
        return out;
    }
};

int WindTunnelAsset::activeTunnels = 0;

class SchlierenOpticsModule : virtual public WindTunnelAsset {
protected:
    double shockwaveAngleDeg;

public:
    SchlierenOpticsModule(string id, double angle) : WindTunnelAsset(id), shockwaveAngleDeg(angle) {}

    void captureShockwave() {
        cout << "Schlieren optics [" << tunnelID << "] oblique shockwave angle: " << shockwaveAngleDeg << " deg." << endl;
    }
};

class ThermalFluxModule : virtual public WindTunnelAsset {
protected:
    double stagnationTempKelvin;

public:
    ThermalFluxModule(string id, double temp) : WindTunnelAsset(id), stagnationTempKelvin(temp) {}

    void monitorHeatShield() {
        if (stagnationTempKelvin > 2800.0) {
            throw AerodynamicStallException("THERMAL OVERLOAD: Stagnation temperature exceeded 2800 K limit.");
        }
        cout << "Thermal sensor [" << tunnelID << "] stagnation temp: " << stagnationTempKelvin << " K." << endl;
    }
};

class HypersonicTestSection : public SchlierenOpticsModule, public ThermalFluxModule {
private:
    MachCompressorArray compressor;
    TelemetryBuffer<double> machLog;
    double targetMach;

public:
    HypersonicTestSection(string id, double angle, double temp, int stages, double pressure, double mach)
        : WindTunnelAsset(id),
          SchlierenOpticsModule(id, angle),
          ThermalFluxModule(id, temp),
          compressor(stages, pressure),
          targetMach(mach) {
        machLog.logReading(mach - 0.4);
        machLog.logReading(mach);
        machLog.logReading(mach - 0.1);
    }

    ~HypersonicTestSection() {
        cout << "Test section " << tunnelID << " depressurized and valves locked." << endl;
    }

    bool operator>(const HypersonicTestSection& other) const {
        return this->targetMach > other.targetMach;
    }

    void runAerodynamicTest() override {
        cout << "\n--- Hypersonic Wind Tunnel Telemetry: " << *this << " ---" << endl;
        compressor.verifyAirflow();
        captureShockwave();
        monitorHeatShield();
        cout << "Peak Recorded Velocity: Mach " << fixed << setprecision(2) << machLog.getPeakReading() << endl;
    }
};

int main() {
    HypersonicTestSection* tunnelAlpha = new HypersonicTestSection("AEDC-TUNNEL-9", 14.2, 2150.0, 6, 420.5, 7.50);
    HypersonicTestSection* tunnelBeta = new HypersonicTestSection("NASA-LANGLEY-M8", 11.8, 2950.0, 8, 510.0, 8.20);

    WindTunnelAsset* facility[2] = { tunnelAlpha, tunnelBeta };

    for (int i = 0; i < 2; i++) {
        try {
            facility[i]->runAerodynamicTest();
        } catch (const AerodynamicStallException& e) {
            cout << "EXCEPTION CAUGHT -> " << e.what() << endl;
        }
    }

    if (*tunnelBeta > *tunnelAlpha) {
        cout << "\nVelocity Benchmark: NASA-LANGLEY-M8 achieved higher Mach number." << endl;
    }

    cout << "\nActive Wind Tunnels: " << WindTunnelAsset::activeTunnels << endl;

    for (int i = 0; i < 2; i++) {
        delete facility[i];
    }

    cout << "Active Tunnels After Shutdown: " << WindTunnelAsset::activeTunnels << endl;

    return 0;
}
