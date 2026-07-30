# Security policy

## Supported scope

This project is an experimental firmware and flashing workflow for one
verified ESP32 handheld. It is not a general-purpose production flasher.

## Never commit device data

Full Flash backups, NVS partitions, core dumps and serial logs can contain
Wi-Fi credentials, save data, MAC-derived identifiers or runtime memory. They
are ignored by Git and must be stored outside the repository with owner-only
permissions.

If one of these files is ever pushed to a remote repository:

1. Remove it from all reachable Git history, not only the latest commit.
2. Rotate affected Wi-Fi credentials and any other exposed secret.
3. Revoke or replace any published firmware signing or service credentials.
4. Review GitHub caches, releases and forks before considering the incident
   closed.

## Flashing risk

- Application images target `0x10000` only when the device already has the
  matching partition table.
- A 4 MB factory image written at `0x0` replaces the entire Flash, including
  saves and Wi-Fi settings.
- Back up first, validate the target chip and partition layout, and verify the
  written bytes before rebooting.
- Never publish a factory image assembled from a real-device readback.

## Reporting

Do not open a public issue containing credentials, Flash dumps or serial logs.
Use GitHub's private vulnerability reporting channel once it is enabled for
the repository.
