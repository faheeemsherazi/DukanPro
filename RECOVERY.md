# DukanPro checkout and recovery

Select **Card** after using an external terminal. Use **Exact** to fill the bill plus outstanding debt, or enter a smaller approved amount for a registered customer. Confirm only after the terminal approves that amount. The app records the payment method and amount. It cannot authorize, refund or reconcile payments. Check the terminal before retrying any interrupted sale.

## Optional offsite backup

In Settings, open **Backup & recovery** and choose a private folder managed by your cloud sync client. DukanPro creates a complete timestamped SQLite snapshot immediately and every hour while signed in. Use **Back up now** after important changes and before closing. Verify the upload on another device. Offline changes since the last successful upload can be lost if the device fails.

Snapshots contain personal information and password hashes in an unencrypted database. Use restricted, encrypted storage. Keep the live database outside synced folders. Turn off backups before changing devices. Old snapshots remain until manually removed. Monitor storage usage.

## Recover on another computer

1. Close DukanPro. Download a trusted snapshot and copy it to a new private, writable local folder outside cloud sync. Keep the downloaded original untouched.
2. Run the following from the build folder, substituting the absolute path to the local copy.

   ```sh
   DUKANPRO_RESTORE_DB="/path/to/local/copy.db" ./DukanPro
   ```

3. Sign in with the credentials from the snapshot. Check recent sales, stock and customer balances against records. The local copy becomes writable immediately. Keep the same environment variable in your launcher to continue using it. Without it the application uses the original default database path.
4. Select a private backup folder on the replacement computer and verify a fresh upload. Use one active register database. Backup files do not merge changes from multiple computers.
