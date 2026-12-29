# Security policy

On Linux, Pawbyte uses local compositor IPC and session D-Bus to read window geometry. On Windows, native WinEvent notifications and local window rectangles provide geometry; the optional per-user startup setting uses the Run registry key. It does not require network access, credentials, or elevated privileges at runtime.

The newest preview release is the main target for fixes; earlier previews are not maintained independently.

If you discover a possible vulnerability, avoid sharing passwords, tokens or other sensitive data in a public issue. If private vulnerability reporting is enabled in the repository, use the Security tab to report it privately. Otherwise, contact the repository maintainer through their GitHub profile to arrange a private report. Include the affected version and reproducible details.

Do not run the installer as root. Review changes to compositor integration and package scripts before merging.
