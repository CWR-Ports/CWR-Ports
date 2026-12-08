package com.cwr.poseidon;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.graphics.Typeface;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.DocumentsContract;
import android.provider.Settings;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.List;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

public class LauncherActivity extends Activity {
    private static final String PREFS_NAME = "CWR_Prefs";
    private static final String KEY_ASSET_PATH = "saved_asset_path";
    private static final String KEY_NOSPLASH = "launch_nosplash";
    private static final String KEY_DEV = "launch_dev";
    private static final String KEY_EXTRA_ARGS = "launch_extra_args";
    private static final int REQ_PICK_FOLDER = 9999;
    private static final int REQ_EXPORT_LOG = 9998;

    private TextView mPermissionStatus;
    private TextView mFolderStatus;
    private CheckBox mNoSplashCheck;
    private CheckBox mDevCheck;
    private EditText mExtraArgsInput;
    private TextView mLogOutput;
    private ScrollView mLogScroll;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        ScrollView rootScroll = new ScrollView(this);
        rootScroll.setBackgroundColor(Color.parseColor("#12161B"));

        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = dp(16);
        root.setPadding(pad, pad, pad, pad);
        rootScroll.addView(root, new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        TextView title = new TextView(this);
        title.setText("Arma: CWA Remastered — Android Launcher");
        title.setTextColor(Color.WHITE);
        title.setTextSize(18f);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        root.addView(title);

        // Storage permission row
        mPermissionStatus = makeInfoText();
        root.addView(mPermissionStatus);

        Button permBtn = new Button(this);
        permBtn.setText("Grant All Files Access");
        permBtn.setOnClickListener(v -> openAllFilesSettings());
        root.addView(permBtn);

        // Game folder row
        mFolderStatus = makeInfoText();
        root.addView(mFolderStatus);

        Button pickBtn = new Button(this);
        pickBtn.setText("Select / Change Game Folder");
        pickBtn.setOnClickListener(v -> openFolderPicker());
        root.addView(pickBtn);

        // Launch options
        SharedPreferences prefs = getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);

        mNoSplashCheck = new CheckBox(this);
        mNoSplashCheck.setText("-nosplash (skip intro splash)");
        mNoSplashCheck.setTextColor(Color.LTGRAY);
        mNoSplashCheck.setChecked(prefs.getBoolean(KEY_NOSPLASH, false));
        root.addView(mNoSplashCheck);

        mDevCheck = new CheckBox(this);
        mDevCheck.setText("--dev (enable F8 debug overlay)");
        mDevCheck.setTextColor(Color.LTGRAY);
        mDevCheck.setChecked(prefs.getBoolean(KEY_DEV, false));
        root.addView(mDevCheck);

        mExtraArgsInput = new EditText(this);
        mExtraArgsInput.setHint("Extra args (e.g. -mod=@MyMod)");
        mExtraArgsInput.setTextColor(Color.WHITE);
        mExtraArgsInput.setHintTextColor(Color.GRAY);
        mExtraArgsInput.setText(prefs.getString(KEY_EXTRA_ARGS, ""));
        root.addView(mExtraArgsInput);

        // Launch button
        Button launchBtn = new Button(this);
        launchBtn.setText("Launch Game");
        launchBtn.setBackgroundColor(Color.parseColor("#2E7D32"));
        launchBtn.setTextColor(Color.WHITE);
        launchBtn.setOnClickListener(v -> launchGame());
        root.addView(launchBtn);

        // Log viewer header + actions
        TextView logHeader = new TextView(this);
        logHeader.setText("\nLogs (Boot + App Logcat):");
        logHeader.setTextColor(Color.WHITE);
        logHeader.setTypeface(Typeface.DEFAULT_BOLD);
        root.addView(logHeader);

        LinearLayout logBtnRow = new LinearLayout(this);
        logBtnRow.setOrientation(LinearLayout.HORIZONTAL);
        Button refreshLogsBtn = new Button(this);
        refreshLogsBtn.setText("Refresh Logs");
        refreshLogsBtn.setOnClickListener(v -> refreshLogs());
        Button copyLogsBtn = new Button(this);
        copyLogsBtn.setText("Copy Logs");
        copyLogsBtn.setOnClickListener(v -> copyLogs());
        Button exportLogsBtn = new Button(this);
        exportLogsBtn.setText("Export .zip");
        exportLogsBtn.setOnClickListener(v -> exportLogs());
        logBtnRow.addView(refreshLogsBtn);
        logBtnRow.addView(copyLogsBtn);
        logBtnRow.addView(exportLogsBtn);
        root.addView(logBtnRow);

        mLogScroll = new ScrollView(this);
        mLogScroll.setBackgroundColor(Color.parseColor("#0B0E12"));
        mLogOutput = new TextView(this);
        mLogOutput.setTypeface(Typeface.MONOSPACE);
        mLogOutput.setTextColor(Color.parseColor("#D0D8E0"));
        mLogOutput.setTextSize(11f);
        mLogOutput.setPadding(dp(8), dp(8), dp(8), dp(8));
        mLogOutput.setTextIsSelectable(true);
        mLogScroll.addView(mLogOutput);
        LinearLayout.LayoutParams logLp = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, dp(260));
        logLp.topMargin = dp(6);
        root.addView(mLogScroll, logLp);

        setContentView(rootScroll);
        refreshStatus();
        refreshLogs();
    }

    @Override
    protected void onResume() {
        super.onResume();
        refreshStatus();
        refreshLogs();
    }

    private TextView makeInfoText() {
        TextView tv = new TextView(this);
        tv.setTextColor(Color.parseColor("#B8C4D0"));
        tv.setPadding(0, dp(8), 0, dp(4));
        return tv;
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }

    private boolean hasStoragePermission() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            return Environment.isExternalStorageManager();
        }
        return true;
    }

    private void refreshStatus() {
        boolean permOk = hasStoragePermission();
        mPermissionStatus.setText("Storage Permission: " + (permOk ? "GRANTED" : "MISSING (All Files Access required)"));
        mPermissionStatus.setTextColor(permOk ? Color.parseColor("#81C784") : Color.parseColor("#E57373"));

        SharedPreferences prefs = getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
        String path = prefs.getString(KEY_ASSET_PATH, "");
        if (path.isEmpty()) {
            mFolderStatus.setText("Game Folder: Not selected");
            mFolderStatus.setTextColor(Color.parseColor("#FFB74D"));
        } else {
            File dir = new File(path);
            boolean exists = dir.exists() && dir.isDirectory();
            boolean hasDta = exists && (new File(dir, "Dta").exists() || new File(dir, "dta").exists());
            boolean hasFonts = exists && (new File(dir, "Fonts").exists() || new File(dir, "fonts").exists());
            String summary = "Game Folder: " + path + "\n"
                    + "  Exists=" + exists + " | Dta=" + hasDta + " | Fonts=" + hasFonts;
            mFolderStatus.setText(summary);
            mFolderStatus.setTextColor((exists && hasDta) ? Color.parseColor("#81C784") : Color.parseColor("#FFB74D"));
        }
    }

    private void openAllFilesSettings() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try {
                Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
                intent.setData(Uri.fromParts("package", getPackageName(), null));
                startActivity(intent);
            } catch (Exception e) {
                Toast.makeText(this, "Open Settings -> Apps -> Poseidon -> Permissions manually", Toast.LENGTH_LONG).show();
            }
        } else {
            Toast.makeText(this, "All Files Access is only needed on Android 11+", Toast.LENGTH_SHORT).show();
        }
    }

    private void openFolderPicker() {
        try {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);
            intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
            startActivityForResult(intent, REQ_PICK_FOLDER);
        } catch (Exception e) {
            Toast.makeText(this, "No folder picker available: " + e.getMessage(), Toast.LENGTH_LONG).show();
        }
    }

    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (requestCode == REQ_PICK_FOLDER && resultCode == RESULT_OK && data != null && data.getData() != null) {
            String realPath = resolveTreeUri(data.getData());
            if (!realPath.isEmpty()) {
                getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
                        .edit()
                        .putString(KEY_ASSET_PATH, realPath)
                        .apply();
            } else {
                Toast.makeText(this, "Could not resolve folder path from URI", Toast.LENGTH_LONG).show();
            }
            refreshStatus();
        } else if (requestCode == REQ_EXPORT_LOG && resultCode == RESULT_OK && data != null && data.getData() != null) {
            try (OutputStream os = getContentResolver().openOutputStream(data.getData())) {
                if (os != null) {
                    writeLogsZip(os);
                    Toast.makeText(this, "Exported logs to .zip", Toast.LENGTH_SHORT).show();
                }
            } catch (Exception e) {
                Toast.makeText(this, "Failed to export logs: " + e.getMessage(), Toast.LENGTH_LONG).show();
            }
        }
    }

    private String resolveTreeUri(Uri uri) {
        String docId = DocumentsContract.getTreeDocumentId(uri);
        if (docId == null) {
            return "";
        }
        if (docId.startsWith("raw:")) {
            return docId.substring(4);
        }
        String[] split = docId.split(":", 2);
        String type = split[0];
        String sub = split.length > 1 ? split[1] : "";
        if ("primary".equalsIgnoreCase(type)) {
            return Environment.getExternalStorageDirectory().getAbsolutePath() + (sub.isEmpty() ? "" : "/" + sub);
        }
        return "/storage/" + type + (sub.isEmpty() ? "" : "/" + sub);
    }

    private void saveLaunchPrefs() {
        getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
                .edit()
                .putBoolean(KEY_NOSPLASH, mNoSplashCheck.isChecked())
                .putBoolean(KEY_DEV, mDevCheck.isChecked())
                .putString(KEY_EXTRA_ARGS, mExtraArgsInput.getText().toString().trim())
                .apply();
    }

    private void launchGame() {
        saveLaunchPrefs();
        if (!hasStoragePermission()) {
            Toast.makeText(this, "Grant All Files Access first", Toast.LENGTH_SHORT).show();
            return;
        }
        String path = getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE).getString(KEY_ASSET_PATH, "");
        if (path.isEmpty()) {
            Toast.makeText(this, "Select your Arma CWA game folder first", Toast.LENGTH_SHORT).show();
            return;
        }

        List<String> args = new ArrayList<>();
        if (mNoSplashCheck.isChecked()) {
            args.add("-nosplash");
        }
        if (mDevCheck.isChecked()) {
            args.add("--dev");
        }
        String extra = mExtraArgsInput.getText().toString().trim();
        if (!extra.isEmpty()) {
            for (String tok : extra.split("\\s+")) {
                if (!tok.isEmpty()) {
                    args.add(tok);
                }
            }
        }

        Intent intent = new Intent(this, PoseidonSDLActivity.class);
        intent.putExtra(PoseidonSDLActivity.EXTRA_ARGS, args.toArray(new String[0]));
        startActivity(intent);
    }

    private void refreshLogs() {
        StringBuilder sb = new StringBuilder();
        File bootLog = new File(getFilesDir(), "Poseidon/poseidon_boot.log");
        if (bootLog.exists()) {
            sb.append("=== poseidon_boot.log ===\n");
            sb.append(readFileTail(bootLog, 120)).append("\n");
        }
        File javaCrash = new File(getFilesDir(), "Poseidon/java_crash.log");
        if (javaCrash.exists()) {
            sb.append("=== java_crash.log ===\n");
            sb.append(readFileTail(javaCrash, 80)).append("\n");
        }
        sb.append("=== App Logcat (last 250 lines) ===\n");
        sb.append(readLogcat(250));
        mLogOutput.setText(sb.toString());
        mLogScroll.post(() -> mLogScroll.fullScroll(ScrollView.FOCUS_DOWN));
    }

    private String readFileTail(File file, int maxLines) {
        List<String> lines = new ArrayList<>();
        try (BufferedReader br = new BufferedReader(new InputStreamReader(new FileInputStream(file), StandardCharsets.UTF_8))) {
            String line;
            while ((line = br.readLine()) != null) {
                lines.add(line);
                if (lines.size() > maxLines) {
                    lines.remove(0);
                }
            }
        } catch (Exception e) {
            return "(error reading " + file.getName() + ": " + e.getMessage() + ")\n";
        }
        StringBuilder out = new StringBuilder();
        for (String l : lines) {
            out.append(l).append('\n');
        }
        return out.toString();
    }

    private String readLogcat(int maxLines, String... extraArgs) {
        StringBuilder out = new StringBuilder();
        try {
            List<String> cmd = new ArrayList<>();
            cmd.add("logcat");
            cmd.add("-d");
            cmd.add("-v");
            cmd.add("time");
            cmd.add("-t");
            cmd.add(String.valueOf(maxLines));
            for (String arg : extraArgs) {
                cmd.add(arg);
            }
            Process proc = new ProcessBuilder(cmd)
                    .redirectErrorStream(true)
                    .start();
            try (BufferedReader br = new BufferedReader(new InputStreamReader(proc.getInputStream(), StandardCharsets.UTF_8))) {
                String line;
                while ((line = br.readLine()) != null) {
                    out.append(line).append('\n');
                }
            }
            proc.waitFor();
        } catch (Exception e) {
            out.append("(logcat unavailable: ").append(e.getMessage()).append(")\n");
        }
        return out.toString();
    }

    private void writeZipTextEntry(ZipOutputStream zos, String name, String content) throws Exception {
        zos.putNextEntry(new ZipEntry(name));
        zos.write(content.getBytes(StandardCharsets.UTF_8));
        zos.closeEntry();
    }

    private void writeZipFileEntry(ZipOutputStream zos, String name, File file) throws Exception {
        if (!file.exists()) {
            return;
        }
        zos.putNextEntry(new ZipEntry(name));
        byte[] buf = new byte[8192];
        try (FileInputStream fis = new FileInputStream(file)) {
            int n;
            while ((n = fis.read(buf)) > 0) {
                zos.write(buf, 0, n);
            }
        }
        zos.closeEntry();
    }

    private void writeLogsZip(OutputStream os) throws Exception {
        try (ZipOutputStream zos = new ZipOutputStream(os)) {
            writeZipFileEntry(zos, "poseidon_boot.log", new File(getFilesDir(), "Poseidon/poseidon_boot.log"));
            writeZipFileEntry(zos, "java_crash.log", new File(getFilesDir(), "Poseidon/java_crash.log"));
            writeZipTextEntry(zos, "logcat_full.txt", readLogcat(10000));
            writeZipTextEntry(zos, "logcat_app_gpu.txt",
                    readLogcat(10000, "-s", "poseidon", "VulkanValidation", "AdrenoVK-0", "DEBUG", "libc"));

            StringBuilder info = new StringBuilder();
            info.append("Model: ").append(Build.MANUFACTURER).append(' ').append(Build.MODEL).append('\n');
            info.append("Hardware/Board: ").append(Build.HARDWARE).append(" / ").append(Build.BOARD).append('\n');
            info.append("Android: ").append(Build.VERSION.RELEASE).append(" (SDK ").append(Build.VERSION.SDK_INT).append(")\n");
            info.append("ABIs: ").append(Arrays.toString(Build.SUPPORTED_ABIS)).append('\n');
            info.append("NoSplash: ").append(mNoSplashCheck != null && mNoSplashCheck.isChecked()).append('\n');
            info.append("DevMode: ").append(mDevCheck != null && mDevCheck.isChecked()).append('\n');
            info.append("ExtraArgs: ").append(mExtraArgsInput != null ? mExtraArgsInput.getText().toString() : "").append('\n');
            writeZipTextEntry(zos, "device_info.txt", info.toString());
        }
    }

    private void copyLogs() {
        ClipboardManager cm = (ClipboardManager) getSystemService(Context.CLIPBOARD_SERVICE);
        if (cm != null) {
            cm.setPrimaryClip(ClipData.newPlainText("Poseidon Logs", mLogOutput.getText()));
            Toast.makeText(this, "Logs copied to clipboard", Toast.LENGTH_SHORT).show();
        }
    }

    private void exportLogs() {
        try {
            Intent intent = new Intent(Intent.ACTION_CREATE_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType("application/zip");
            String stamp = new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(new Date());
            intent.putExtra(Intent.EXTRA_TITLE, "poseidon_logs_" + stamp + ".zip");
            startActivityForResult(intent, REQ_EXPORT_LOG);
        } catch (Exception e) {
            Toast.makeText(this, "Unable to open file saver: " + e.getMessage(), Toast.LENGTH_LONG).show();
        }
    }
}
