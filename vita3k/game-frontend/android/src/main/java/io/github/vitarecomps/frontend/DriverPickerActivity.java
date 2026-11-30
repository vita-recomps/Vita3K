// Vita3K emulator project
// Copyright (C) 2026 Vita3K team
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

package io.github.vitarecomps.frontend;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import android.widget.Toast;

import java.lang.ref.WeakReference;

/**
 * Picks a custom Vulkan driver ZIP via Android's document picker and imports it off the UI thread.
 */
public final class DriverPickerActivity extends Activity {
    private static final String STATE_PICKER_LAUNCHED = "picker_launched";

    private boolean pickerLaunched;
    private AlertDialog activeDialog;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        pickerLaunched = savedInstanceState != null && savedInstanceState.getBoolean(STATE_PICKER_LAUNCHED, false);
        if (!pickerLaunched) {
            pickerLaunched = true;
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT)
                    .addCategory(Intent.CATEGORY_OPENABLE)
                    .setType("*/*")
                    .putExtra(
                            Intent.EXTRA_MIME_TYPES,
                            new String[] {
                                "application/zip",
                                "application/x-zip-compressed",
                                "application/octet-stream"
                            });
            try {
                startActivityForResult(intent, DriverImport.REQUEST);
            } catch (ActivityNotFoundException | SecurityException error) {
                Toast.makeText(this, "Could not open the file picker", Toast.LENGTH_LONG).show();
                finish();
            }
        }
    }

    @Override
    protected void onSaveInstanceState(Bundle outState) {
        super.onSaveInstanceState(outState);
        outState.putBoolean(STATE_PICKER_LAUNCHED, pickerLaunched);
    }

    @Override
    protected void onDestroy() {
        dismissDialog();
        super.onDestroy();
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode != DriverImport.REQUEST)
            return;
        Uri uri = resultCode == RESULT_OK && data != null ? data.getData() : null;
        if (uri == null) {
            finish();
            return;
        }
        showProgressDialog();
        WeakReference<DriverPickerActivity> owner = new WeakReference<>(this);
        DriverImport.importUri(
                this,
                uri,
                (installedId, errorMessage) -> {
                    DriverPickerActivity activity = owner.get();
                    if (activity == null)
                        return;
                    activity.runOnUiThread(
                            () -> {
                                if (activity.isFinishing() || activity.isDestroyed())
                                    return;
                                activity.dismissDialog();
                                activity.showResultDialog(installedId, errorMessage);
                            });
                });
    }

    private void showProgressDialog() {
        dismissDialog();
        activeDialog =
                new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                        .setTitle("GPU driver")
                        .setMessage("Importing driver package…")
                        .setCancelable(false)
                        .show();
    }

    private void showResultDialog(String installedId, String errorMessage) {
        String title = installedId != null ? "Driver imported" : "Driver not imported";
        String message =
                installedId != null
                        ? "Saved as "
                                + installedId
                                + ".\n\n"
                                + "Select it under Debug > GPU driver (or leave Auto to use the"
                                + " newest package) and restart the app to apply it.\n\n"
                                + "Custom Vulkan drivers (such as Turnip) only work on compatible"
                                + " GPUs. If a custom driver crashes during startup, the next"
                                + " launch automatically falls back to the device's own driver."
                        : (errorMessage != null
                                ? errorMessage
                                : "Could not import the selected driver package.");
        activeDialog =
                new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                        .setTitle(title)
                        .setMessage(message)
                        .setCancelable(false)
                        .setPositiveButton("OK", (dialog, which) -> finish())
                        .setOnDismissListener(
                                dialog -> {
                                    if (!isFinishing() && !isDestroyed())
                                        finish();
                                })
                        .show();
    }

    private void dismissDialog() {
        if (activeDialog != null) {
            if (activeDialog.isShowing())
                activeDialog.dismiss();
            activeDialog = null;
        }
    }
}
