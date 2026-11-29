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
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.OpenableColumns;
import android.util.Log;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * Imports user-selected Vulkan driver ZIP packages into the app's drivers/ folder
 * for android_install_driver_packages() to unpack on the next launch.
 */
public final class DriverImport {
    private static final String TAG = "DriverImport";

    static final int REQUEST = 4761;

    interface Callback {
        void onComplete(String installedId, String errorMessage);
    }

    private static final ExecutorService WORKER =
            Executors.newSingleThreadExecutor(
                    runnable -> {
                        Thread thread = new Thread(runnable, "driver-import");
                        thread.setDaemon(true);
                        return thread;
                    });

    private DriverImport() {}

    public static void pick(Activity activity) {
        if (activity == null || activity.isFinishing() || activity.isDestroyed())
            return;
        activity.startActivity(new Intent(activity, DriverPickerActivity.class));
    }

    static void importUri(Context context, Uri uri, Callback callback) {
        Context appContext = context.getApplicationContext();
        WORKER.execute(
                () -> {
                    try {
                        String displayName = queryDisplayName(appContext, uri);
                        File driversDir = new File(ImportDiagnostics.base(appContext), "drivers");
                        String installed;
                        try (InputStream in = appContext.getContentResolver().openInputStream(uri)) {
                            installed =
                                    DriverPackage.install(
                                            in, displayName, appContext.getCacheDir(), driversDir);
                        }
                        ImportDiagnostics.note(
                                appContext,
                                "Driver imported: " + installed + " (applies after restart).");
                        callback.onComplete(installed, null);
                    } catch (IOException | RuntimeException error) {
                        Log.w(TAG, "Driver import failed", error);
                        String message =
                                error.getMessage() != null && !error.getMessage().isEmpty()
                                        ? error.getMessage()
                                        : error.toString();
                        ImportDiagnostics.note(appContext, "Driver import failed: " + message);
                        callback.onComplete(null, message);
                    }
                });
    }

    private static String queryDisplayName(Context context, Uri uri) {
        try (Cursor cursor =
                context.getContentResolver()
                        .query(
                                uri,
                                new String[] {OpenableColumns.DISPLAY_NAME},
                                null,
                                null,
                                null)) {
            if (cursor != null && cursor.moveToFirst()) {
                String name = cursor.getString(0);
                if (name != null && !name.isEmpty())
                    return name;
            }
        } catch (RuntimeException error) {
            Log.w(TAG, "Could not query display name for driver URI", error);
        }
        return "driver";
    }
}
