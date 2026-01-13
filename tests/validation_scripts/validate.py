import os
import random
import subprocess
import sys
import math

def generate_rc_netlist(filename, num_nodes, num_resistors, num_capacitors):
    with open(filename, 'w') as f:
        f.write(f"* Random RC Circuit with {num_nodes} nodes\n")
        
        # Ensure connectivity to ground and source
        # Pulse: 0 to 5V, delay 1us, rise 10us, fall 10us, width 50us, period 100us
        f.write(f"V1 1 0 PULSE 0 5 1e-6 1e-5 1e-5 5e-5 1e-4\n") # Voltage source at node 1
        
        # Generate Resistors
        for i in range(num_resistors):
            n1 = random.randint(1, num_nodes)
            n2 = random.randint(0, num_nodes)
            while n1 == n2:
                n2 = random.randint(0, num_nodes)
            val = random.uniform(100, 10000)
            f.write(f"R{i} {n1} {n2} {val:.2f}\n")
            
        # Generate Capacitors
        for i in range(num_capacitors):
            n1 = random.randint(1, num_nodes)
            n2 = random.randint(0, num_nodes)
            while n1 == n2:
                n2 = random.randint(0, num_nodes)
            val = random.uniform(1e-9, 1e-6)
            f.write(f"C{i} {n1} {n2} {val:.2e}\n")
            
        # Transient analysis command
        f.write(".TRAN 1e-6 1e-4\n")

def run_spice_lite(netlist, output_csv):
    # Assuming running from project root
    cmd = ["./build/spice_lite", netlist]
    with open(output_csv, 'w') as outfile:
        subprocess.run(cmd, stdout=outfile, check=True) 

def run_ngspice(netlist, output_csv):
    # Create a new netlist with control block
    ng_netlist = netlist + ".ng"
    with open(netlist, 'r') as f:
        content = f.read()
    
    with open(ng_netlist, 'w') as f:
        f.write(content)
        f.write("\n.control\n")
        f.write("tran 1e-6 1e-4\n")
        f.write("wrdata " + output_csv + " v(2)\n")
        f.write("quit\n")
        f.write(".endc\n")
    
    # NGSPICE might not be installed, handle gracefully
    try:
        # Capture output for debugging
        result = subprocess.run(["ngspice", "-b", ng_netlist], check=True, capture_output=True, text=True)
    except subprocess.CalledProcessError as e:
        print("NGSPICE failed:")
        print(e.stderr)
        print(e.stdout)
        return False
    return True

def interp(x, x_vals, y_vals):
    # Simple linear interpolation
    # Assumes x_vals are sorted
    if x <= x_vals[0]: return y_vals[0]
    if x >= x_vals[-1]: return y_vals[-1]
    
    # Find interval
    for i in range(len(x_vals) - 1):
        if x_vals[i] <= x and x <= x_vals[i+1]:
            t = (x - x_vals[i]) / (x_vals[i+1] - x_vals[i])
            return y_vals[i] + t * (y_vals[i+1] - y_vals[i])
    return 0.0

def compare_results(lite_csv, ngspice_csv):
    # Load SPICE-Lite results
    lite_data = []
    with open(lite_csv, 'r') as f:
        header = f.readline()
        for line in f:
            if line.strip():
                parts = line.strip().split(',')
                # Time, V(1), V(2), ...
                # We want V(2) which is index 2 (Time is 0, V(1) is 1)
                if len(parts) > 2:
                    try:
                        lite_data.append((float(parts[0]), float(parts[2])))
                    except ValueError:
                        continue
    
    # Load NGSPICE results (space separated)
    ng_data = []
    try:
        with open(ngspice_csv, 'r') as f:
            for line in f:
                parts = line.split()
                if len(parts) >= 2:
                    try:
                        ng_data.append((float(parts[0]), float(parts[1])))
                    except ValueError:
                        continue
    except FileNotFoundError:
        return

    if not lite_data or not ng_data:
        print("No data to compare.")
        return

    # Compare
    # Interpolate NGSPICE to SPICE-Lite time points
    lite_times = [x[0] for x in lite_data]
    lite_vals = [x[1] for x in lite_data]
    ng_times = [x[0] for x in ng_data]
    ng_vals = [x[1] for x in ng_data]
    
    max_diff = 0.0
    sum_diff = 0.0
    count = 0
    
    for i in range(len(lite_times)):
        t = lite_times[i]
        val_lite = lite_vals[i]
        val_ng = interp(t, ng_times, ng_vals)
        
        diff = abs(val_lite - val_ng)
        if diff > max_diff: max_diff = diff
        sum_diff += diff
        count += 1
    
    avg_diff = sum_diff / count if count > 0 else 0.0
    
    print(f"Max Difference: {max_diff:.6f} V")
    print(f"Avg Difference: {avg_diff:.6f} V")
    
    if max_diff < 0.05:
        print("VALIDATION PASSED")
    else:
        print("VALIDATION FAILED")

if __name__ == "__main__":
    netlist = "test.cir"
    generate_rc_netlist(netlist, 10, 20, 10)
    
    print("Running SPICE-Lite...")
    run_spice_lite(netlist, "lite_out.csv")
    
    print("SPICE-Lite run complete. Output in lite_out.csv")
    
    # Check if ngspice is installed
    import shutil
    ngspice_path = shutil.which("ngspice")
    if ngspice_path:
        print(f"Found ngspice at: {ngspice_path}")
        if run_ngspice(netlist, "ng_out.txt"):
            compare_results("lite_out.csv", "ng_out.txt")
    else:
        print("NGSPICE not found in PATH. PATH is:")
        print(os.environ.get('PATH'))
        print("Attempting to run 'ngspice' anyway...")
        if run_ngspice(netlist, "ng_out.txt"):
            compare_results("lite_out.csv", "ng_out.txt")
