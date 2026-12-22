import streamlit as st

st.set_page_config(
    page_title="Linux System Administration Toolkit",
    page_icon="🐧",
    layout="wide"
)

st.title("🐧 Linux System Administration Toolkit")
st.write("Operating Systems Project")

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
choice = st.sidebar.selectbox("Select Module", modules)
st.header(choice)
st.info("Selected module: " + choice)
st.caption("Linux System Administration Toolkit")
