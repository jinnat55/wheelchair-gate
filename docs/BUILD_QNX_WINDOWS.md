# Setting up QNX 8.0 from a Windows laptop (4 GB RAM)

1. Create a myQNX account and request the free non-commercial license at https://qnx.com/getqnx. Accept it, then deploy it in My Account > License Manager.
2. Install **QNX Software Center** and sign in. Install **QNX SDP 8.0** and the **QNX SDP 8.0 Quick Start Target Image for QEMU**.
3. Choose one way to get a QNX 8.0 target:
   - **WSL2 (Ubuntu 22.04/24.04) + QEMU**: matches the documented QEMU flow. Install SDP inside WSL or point WSL at the Windows install. With 4 GB RAM give WSL about 1.5 GB and the QNX guest 512 MB.
   - **VirtualBox**: `mkqnximage` can create a VirtualBox image on Windows. Check with the organisers whether VirtualBox counts as a valid QNX 8.0 target before relying on it.
4. In a Windows `cmd`, run `qnxsdp-env.bat` from the SDP folder *before* `mkqnximage` or `qcc`. If Windows blocks `qcc.exe`, unblock it in file properties.
5. Boot the image, log in (`root`), and run `uname -a`: it should report QNX 8.0.
6. Build with `scripts\build.bat`, copy the binaries and `run_scenarios.sh` into the guest, run the scenarios.

Take a screenshot of `uname -a` and of the scenario run: the hackathon requires that the project genuinely runs on QNX.
