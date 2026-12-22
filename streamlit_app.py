
import streamlit as st
import platform
import shutil
import os
import copy
import stat
from datetime import datetime


# PAGE CONFIGURATION
st.set_page_config(
    page_title="Linux System Administration Toolkit",
    page_icon="🐧",
    layout="wide"
)


# MAIN TITLE
st.title("🐧 Linux System Administration Toolkit")
st.subheader("Operating Systems Project")
st.caption("Interactive Educational Demonstration")


# SESSION STATE
if "files" not in st.session_state:
    st.session_state.files = {}

if "logs" not in st.session_state:
    st.session_state.logs = []

if "processes" not in st.session_state:
    st.session_state.processes = {
        103: "firefox",
        104: "systemd"
    }


files = st.session_state.files
processes = st.session_state.processes


# HELPER FUNCTIONS
def log(message):
    st.session_state.logs.append(
        datetime.now().strftime("%H:%M:%S") + " - " + message
    )


def success(message):
    st.success(message)
    log(message)


def valid_name(name):
    return (
        bool(name.strip())
        and "/" not in name
        and "\\" not in name
        and name not in [".", ".."]
    )


# MODULE LIST
modules = [
    "System Information",
    "Process Monitoring",
    "File and Directory Management",
    "Process Creation (fork)",
    "Process Execution (exec)",
    "Process Termination and Synchronization",
    "File Permissions Management",
    "Advanced Features"
]


# SIDEBAR
choice = st.sidebar.selectbox(
    "Select Module",
    modules
)

st.header(choice)


# MODULE 1: SYSTEM INFORMATION
if choice == "System Information":

    if st.button("Display System Information"):

        st.write("Operating System:", platform.system())
        st.write("Kernel Version:", platform.release())
        st.write("Architecture:", platform.machine())
        st.write("CPU Cores:", os.cpu_count())
        st.write("Date and Time:", datetime.now())

        log("Displayed system information")


# MODULE 2: PROCESS MONITORING
elif choice == "Process Monitoring":

    st.info("Simulated process environment")

    option = st.selectbox(
        "Select Operation",
        [
            "Display Running Processes",
            "Search for a Process",
            "Terminate a Process"
        ]
    )

    if option == "Display Running Processes":

        if st.button("Display Processes"):

            st.table([
                {"PID": pid, "Process": name}
                for pid, name in processes.items()
            ])

            log("Displayed processes")

    elif option == "Search for a Process":

        name = st.text_input("Enter Process Name")

        if st.button("Search"):

            results = [
                {"PID": pid, "Process": value}
                for pid, value in processes.items()
                if name.lower() in value.lower()
            ]

            if results and name.strip():
                st.table(results)
            else:
                st.warning("Process not found")

    elif option == "Terminate a Process":

        pid = st.number_input(
            "Enter Process ID",
            min_value=1,
            step=1
        )

        if st.button("Terminate Process"):

            if pid in processes:
                del processes[pid]
                success("Demo process terminated")
            else:
                st.error("Process not found")


# MODULE 3: FILE AND DIRECTORY MANAGEMENT
elif choice == "File and Directory Management":

    st.info("Files are stored in a virtual workspace.")

    option = st.selectbox(
        "Select Operation",
        [
            "Create File",
            "Create Directory",
            "Copy File",
            "Rename/Move File",
            "Delete File",
            "List Files",
            "Display File Information"
        ]
    )

    if option == "List Files":

        if st.button("List Files"):

            if files:
                st.table([
                    {
                        "Name": name,
                        "Type": data["type"],
                        "Permission": data["permission"]
                    }
                    for name, data in files.items()
                ])
            else:
                st.info("No files available.")

    else:

        name = st.text_input("Enter File or Directory Name")

        if option == "Create File":

            content = st.text_area("File Content")

            if st.button("Create File"):

                if valid_name(name) and name not in files:

                    files[name] = {
                        "type": "File",
                        "content": content,
                        "permission": "644"
                    }

                    success("File created successfully")

                else:
                    st.error("Invalid or existing name")

        elif option == "Create Directory":

            if st.button("Create Directory"):

                if valid_name(name) and name not in files:

                    files[name] = {
                        "type": "Directory",
                        "permission": "755"
                    }

                    success("Directory created successfully")

                else:
                    st.error("Invalid or existing name")

        elif option in ["Copy File", "Rename/Move File"]:

            new_name = st.text_input("Enter Destination Name")

            if st.button("Run"):

                if (
                    name in files
                    and valid_name(new_name)
                    and new_name not in files
                ):

                    files[new_name] = copy.deepcopy(files[name])

                    if option == "Rename/Move File":
                        del files[name]

                    success("Operation completed successfully")

                else:
                    st.error("Invalid source or destination")

        elif option == "Delete File":

            if st.button("Delete File"):

                if name in files:
                    del files[name]
                    success("File deleted successfully")
                else:
                    st.error("File not found")

        elif option == "Display File Information":

            if st.button("Display Information"):

                if name in files:
                    st.write(files[name])
                else:
                    st.error("File not found")


# MODULE 4: PROCESS CREATION (FORK)
elif choice == "Process Creation (fork)":

    st.info("Simulation of the fork() system call")

    if st.button("Create Child Processes"):

        st.code(
            "Parent PID: 1000\n"
            "Child 1 PID: 1001\n"
            "Child 2 PID: 1002\n"
            "Child 1: Sum of 1 to 1000 = "
            + str(sum(range(1, 1001)))
            + "\nChild 2: Virtual directory entries = "
            + str(len(files))
            + "\nParent: Both children completed."
        )

        log("Demonstrated fork()")


# MODULE 5: PROCESS EXECUTION (EXEC)
elif choice == "Process Execution (exec)":

    st.info("Simulation of the exec() system call")

    option = st.selectbox(
        "Select Demonstration",
        [
            "Successful Execution",
            "Failed Execution"
        ]
    )

    if st.button("Execute"):

        if option == "Successful Execution":

            st.code(
                "Before exec() call\n"
                "Hello from the executed program!\n"
                "Exit status: 0"
            )

        else:

            st.code(
                "Before exec() call\n"
                "exec() failed: Program not found\n"
                "Exit status: 127"
            )

        log("Demonstrated exec()")

    st.write(
        "exec() replaces the current process program "
        "with a new program."
    )


# MODULE 6: PROCESS TERMINATION AND SYNCHRONIZATION
elif choice == "Process Termination and Synchronization":

    st.info("Educational process simulations")

    option = st.selectbox(
        "Select Operation",
        [
            "exit(0) - Success",
            "exit(1) - Failure",
            "waitpid() with WNOHANG",
            "Orphan Process",
            "Zombie Process",
            "Explain Process Types"
        ]
    )

    if st.button("Run Demonstration"):

        outputs = {

            "exit(0) - Success":
                "Child completed successfully.\n"
                "Parent collected exit status 0.",

            "exit(1) - Failure":
                "Child terminated with an error.\n"
                "Parent collected exit status 1.",

            "waitpid() with WNOHANG":
                "Child is running.\n"
                "Parent continues without blocking.\n"
                "Child completed.",

            "Orphan Process":
                "Parent terminated before child.\n"
                "Child is adopted by a system reaper.",

            "Zombie Process":
                "Child terminated.\n"
                "Parent has not collected exit status.\n"
                "Parent calls wait() to reap child.",

            "Explain Process Types":
                "Normal: Running or completed normally.\n"
                "Orphan: Parent exits before child.\n"
                "Zombie: Exited child awaiting collection."
        }

        st.code(outputs[option])
        log(option)


# MODULE 7: FILE PERMISSIONS MANAGEMENT
elif choice == "File Permissions Management":

    name = st.text_input("Enter Virtual File Name")

    permission = st.text_input(
        "Enter Permission",
        value="755"
    )

    if st.button("Change Permission"):

        if name not in files:

            st.error("Create the file in Module 3 first.")

        elif (
            len(permission) != 3
            or any(c not in "01234567" for c in permission)
        ):

            st.error("Enter valid octal permissions")

        else:

            files[name]["permission"] = permission

            success("Permissions updated successfully")

            st.code(
                stat.filemode(
                    stat.S_IFREG | int(permission, 8)
                )[1:]
            )

    st.write("Read (r) = 4")
    st.write("Write (w) = 2")
    st.write("Execute (x) = 1")

    st.code(
        "755 = rwxr-xr-x\n"
        "644 = rw-r--r--\n"
        "700 = rwx------"
    )


# MODULE 8: ADVANCED FEATURES
elif choice == "Advanced Features":

    option = st.selectbox(
        "Select Advanced Feature",
        [
            "System Health Report",
            "Automatic Backup",
            "Process Status Search",
            "View Execution Log",
            "Permission Analyzer",
            "Resource Warning",
            "Multiple Child Management",
            "Integration Challenge"
        ]
    )


    # SYSTEM HEALTH REPORT
    if option == "System Health Report":

        if st.button("Generate Report"):

            disk = shutil.disk_usage("/")

            st.write("Operating System:", platform.system())
            st.write("CPU Cores:", os.cpu_count())

            st.metric(
                "Disk Usage",
                f"{disk.used / disk.total * 100:.2f}%"
            )

            log("Generated health report")


    # AUTOMATIC BACKUP
    elif option == "Automatic Backup":

        name = st.text_input("Virtual File Name")

        if st.button("Create Backup"):

            if name in files and name + ".bak" not in files:

                files[name + ".bak"] = copy.deepcopy(files[name])

                success("Backup created successfully")

            else:
                st.error("File missing or backup already exists")


    # PROCESS STATUS SEARCH
    elif option == "Process Status Search":

        pid = st.number_input(
            "Enter Demo PID",
            min_value=1,
            step=1
        )

        if st.button("Check Status"):

            if pid in processes:

                st.write("Process:", processes[pid])
                st.write("Simulated Status: Running")

            else:
                st.warning("Process not found")


    # VIEW EXECUTION LOG
    elif option == "View Execution Log":

        if st.button("Show Logs"):

            st.code(
                "\n".join(st.session_state.logs)
                or "No operations recorded"
            )


    # PERMISSION ANALYZER
    elif option == "Permission Analyzer":

        permission = st.text_input(
            "Enter Permission",
            value="755"
        )

        if st.button("Analyze"):

            if (
                len(permission) == 3
                and all(c in "01234567" for c in permission)
            ):

                for role, digit in zip(
                    ["Owner", "Group", "Others"],
                    permission
                ):

                    value = int(digit)

                    rights = []

                    if value & 4:
                        rights.append("Read")

                    if value & 2:
                        rights.append("Write")

                    if value & 1:
                        rights.append("Execute")

                    st.write(
                        role + ":",
                        ", ".join(rights) or "No access"
                    )

            else:
                st.error("Invalid permission")


    # RESOURCE WARNING
    elif option == "Resource Warning":

        if st.button("Check Resources"):

            disk = shutil.disk_usage("/")

            usage = disk.used / disk.total * 100

            st.metric(
                "Disk Usage",
                f"{usage:.2f}%"
            )

            if usage > 80:
                st.warning("High disk usage")
            else:
                st.success("Disk usage is normal")


    # MULTIPLE CHILD MANAGEMENT
    elif option == "Multiple Child Management":

        count = st.slider(
            "Number of Demo Child Processes",
            1, 5, 3
        )

        if st.button("Create Children"):

            for i in range(count):

                st.write(
                    f"Child {i + 1}: Task completed"
                )

            success("All demo child processes completed")


    # INTEGRATION CHALLENGE
    elif option == "Integration Challenge":

        if st.button("Run Integration Challenge"):

            files["demo_report.txt"] = {
                "type": "File",
                "content": "System report",
                "permission": "644"
            }

            files["demo_report.txt.bak"] = copy.deepcopy(
                files["demo_report.txt"]
            )

            st.success("Step 1: Virtual file created")
            st.success("Step 2: Content written")
            st.success("Step 3: Permission set to 644")
            st.success("Step 4: Backup created")

            log("Integration challenge completed")


# FOOTER
st.divider()

st.caption(
    "Linux System Administration Toolkit | OS Project"
)
