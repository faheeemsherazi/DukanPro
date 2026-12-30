# DukanPro

Desktop retail register for a single shop. Requires CMake 3.20+, C++20, Qt 6 Widgets, Network, PrintSupport and SQL with the SQLite driver.

```sh
cmake -S . -B build
cmake --build build -j 4
ctest --test-dir build --output-on-failure
./build/DukanPro
```

Back up your existing database before upgrading. On an empty database, create the admin password at first launch. Store it securely. The previous hard-coded recovery PIN has been removed. Existing accounts retain their previous password format until the password is changed. Passwords created with this version require this version to sign in.

## Daily use

- **F1 Overview** shows today's sales, order count, outstanding balances, a seven-day chart, recent payments and products below five units. Reopen the page to refresh.
- **F2 Register** opens the current basket. Press Ctrl+K to search. A keyboard-style scanner should send a barcode followed by Enter. Double-click a product to add one unit. The catalog shows up to 200 matches, prioritizing exact barcodes.
- **Hold** stores a basket on disk without reserving stock. Resume from **Held** with an empty cart. Recalled items use current prices and availability. Hold again before leaving the app to preserve a resumed basket.
- **F9** opens checkout. Registered customers can carry balances. Exact includes prior debt. For Cash + Card, enter only the cash portion and process the remainder on your external terminal. Verify approval before recording payment. No banking connection or automatic refund is provided.
- **F3 Transactions** filters by date, method, customer or receipt number. Double-click to inspect items. CSV export includes only the visible result set, capped at the latest 2,000 matches. Narrow the dates for larger reports. Collected includes debt payments.
- **F4 Inventory** manages barcodes, prices and stock. Use a unique barcode per product.
- **F5 Customers** manages customer history and balance payments.
- **F6 Settings** manages store details, admin password and [backup and recovery](RECOVERY.md).

The database defaults to the Qt application data directory. The previous Linux database path is honored when present. Keep live data local. Test an upgrade and a restore on copies before use with customer data.

## Returns

In Transactions, open a fully paid walk-in cash receipt and choose the full return action. Inspect every returned item before confirming. The app records a linked negative transaction and restores all stock together. Hand back the cash only after success. No partial, card, split or customer-account refunds are supported. Anyone with store access can perform this action. Use this version only with trusted operators.
