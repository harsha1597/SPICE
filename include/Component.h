#include <string>
#include <vector>
#include <cmath>

enum ComponentType { RESISTOR, CAPACITOR, VOLTAGE_SOURCE, CURRENT_SOURCE };

class Component {
public:
    std::string name;
    ComponentType type;
    std::vector<int> nodes; // Node indices
    double value;

    Component(std::string n, ComponentType t, const std::vector<int>& nds, double v)
        : name(n), type(t), nodes(nds), value(v) {}
    
    virtual ~Component() = default;
};

class Resistor : public Component {
public:
    Resistor(std::string n, int n1, int n2, double r)
        : Component(n, RESISTOR, {n1, n2}, r) {}
};

class Capacitor : public Component {
public:
    double prev_voltage = 0.0;
    double prev_current = 0.0;

    Capacitor(std::string n, int n1, int n2, double c)
        : Component(n, CAPACITOR, {n1, n2}, c) {}
};

class VoltageSource : public Component {
public:
    bool is_pulse = false;
    double v1=0, v2=0, td=0, tr=0, tf=0, pw=0, per=0;

    VoltageSource(std::string n, int n_pos, int n_neg, double v)
        : Component(n, VOLTAGE_SOURCE, {n_pos, n_neg}, v) {}

    void setPulse(double _v1, double _v2, double _td, double _tr, double _tf, double _pw, double _per) {
        is_pulse = true;
        v1 = _v1; v2 = _v2; td = _td; tr = _tr; tf = _tf; pw = _pw; per = _per;
    }

    double getVoltage(double time) {
        if (!is_pulse) return value;
        
        // Simple Pulse implementation
        // Normalize time to period
        if (time < td) return v1;
        
        double t_cycle = fmod(time - td, per);
        
        if (t_cycle < tr) {
            return v1 + (v2 - v1) * (t_cycle / tr);
        } else if (t_cycle < tr + pw) {
            return v2;
        } else if (t_cycle < tr + pw + tf) {
            return v2 + (v1 - v2) * ((t_cycle - tr - pw) / tf);
        } else {
            return v1;
        }
    }
};

class CurrentSource : public Component {
public:
    CurrentSource(std::string n, int n_in, int n_out, double i)
        : Component(n, CURRENT_SOURCE, {n_in, n_out}, i) {}
};
