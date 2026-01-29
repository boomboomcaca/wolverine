# How to install/uninstall wolverines as a service

## SysVinit

1. Locate the init script:
Copy the script [wolverine](wolverine) into the **'/etc/init.d'** directory using the following command:

```bash
# cp wolverine /etc/init.d/
```

2. Set permission:
Make the init scipt executable by running the following comamnd:

```bash
# chmod +x /etc/init.d/wolverine
```

3. Register the init scipt:
Register the init script with the SysV init system by creating symbolic links in the appropriate runlevel directories. Use the following commands:

```bash
# update-rc.d wolverine defaults
```

This will create the necessary symbolic links in the **'/etc/rc\*.d/'** directories to start and stop the service at the specified runlevels.

4. Start the service:
To start the application as a daemon service using the following command:

```bash
# service wolverine start
```

The **'start'** option will execute the corresponding code in the init script, which will start the application as background process.

5. Stop the service:
To stop the service using the following commands:

```bash
# service wolverine stop
```

6. Restart the service:
To restart the service using the following commands:

```bash
# service wolverine restart
```

7. Check the status of the service:
To check the status of the service using the following commands:

```bash
# service wolverine status
```

These commands will execute the corresponding code in the init script to stop or restart the application.

8. Disable the service:
To disable the service using the following commands:

```bash
# update-rc.d -f wolverine remove
```

9. Remove the init script:
To remove the init script using the following commands:

```bash
# rm /etc/init.d/wolverine
```

10. Clean up the symbolic links (optional):
To clean up the symbolic links in the **'/etc/rc\*.d/'** directories, use the following commands:

```bash
# rm /etc/rc*.d/*wolverine*
```

## Systemd

1. Locate the systemd service file:
Copy the script [wolverine.service](wolverine.service) into the **'/etc/systemd/system/'** directory using the following command:

```bash
# cp wolverine.service /etc/systemd/system/
```

2. Reload the systemd manager configuration:
After copying the service file, reload the systemd manager configuration using the following command:

```bash
# systemctl daemon-reload
```

3. Start and enable the service:
Using the following commands to start and enable the service to start automatically on system boot:

```bash
# systemctl start wolverine
# systemctl enable wolverine
```

The **'start'** command will start the service, and the **'enable'** command will create the necessary symbolic links in the **'/etc/systemd/system/multi-user.target.wants/'** directory to start the service at boot.

4. Check the status of the service:
To check the status of the service using the following commands:

```bash
# systemctl status wolverine
```

This command will display the current status of the service and provide information about any errors or warnings.

5. Stop or restart the service:
To stop or restart the service using the following commands:

```bash
# systemctl stop wolverine
# systemctl restart wolverine
```

These commands will stop or restart the service respectively.

6. Disable the service:
To disable the service using the following commands:

```bash
# systemctl disable wolverine
```
