package com.jrickey.battleship;

import static org.junit.Assert.*;
import static org.robolectric.Shadows.shadowOf;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.os.*;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.net.*;
import java.nio.file.*;
import java.util.concurrent.atomic.*;
import org.junit.*;
import org.junit.runner.RunWith;
import org.robolectric.*;
import org.robolectric.annotation.Config;
import org.robolectric.shadows.*;

@RunWith(RobolectricTestRunner.class)
@Config(sdk = 34)
public class BootUpdateFlowTest {
    static final AtomicInteger sRequests = new AtomicInteger();
    static {
        URL.setURLStreamHandlerFactory(p -> !p.equals("https") ? null : new URLStreamHandler() {
            @Override protected URLConnection openConnection(URL u) { sRequests.incrementAndGet(); return new Canned(u); }
            @Override protected URLConnection openConnection(URL u, Proxy x) { return openConnection(u); }
        });
    }
    static final class Canned extends HttpURLConnection {
        Canned(URL u) { super(u); }
        @Override public int getResponseCode() { return 200; }
        @Override public InputStream getInputStream() throws IOException { return Files.newInputStream(Paths.get("release.json")); }
        @Override public void disconnect() { } @Override public boolean usingProxy() { return false; } @Override public void connect() { }
    }
    private Activity activity; private TextView status; private boolean gameStarted;

    @Before public void setUp() { sRequests.set(0); ShadowLog.clear(); ShadowAlertDialog.reset(); }

    private void boot(String installer) throws Exception { bootOn(29, installer); assertAll.run(); setUp(); gameStarted = false; bootOn(34, installer); assertAll.run(); }
    private Runnable assertAll;
    private void bootOn(int api, String installer) throws Exception {
        org.robolectric.util.ReflectionHelpers.setStaticField(Build.VERSION.class, "SDK_INT", 34);
        activity = Robolectric.buildActivity(Activity.class).setup().get();
        status = new TextView(activity); status.setGravity(Gravity.CENTER); status.setText("Preparing assets…"); activity.setContentView(status);
        String self = activity.getPackageName(); PackageManager pm = activity.getPackageManager();
        if (installer != null) {
            if (api >= 30) shadowOf(pm).setInstallSourceInfo(self, installer, installer);
            else pm.setInstallerPackageName(self, installer);
        }
        org.robolectric.util.ReflectionHelpers.setStaticField(Build.VERSION.class, "SDK_INT", api);
        new UpdatePrompt(activity, status, () -> gameStarted = true).run();
        for (int i = 0; i < 100 && !gameStarted && ShadowAlertDialog.getLatestAlertDialog() == null; i++) { Thread.sleep(20); shadowOf(Looper.getMainLooper()).idle(); }
        StringBuilder b = new StringBuilder("API " + Build.VERSION.SDK_INT + " installer=" + installer + " requests=" + sRequests.get()
            + " dialog=" + (ShadowAlertDialog.getLatestAlertDialog() != null) + " gameStarted=" + gameStarted);
        for (ShadowLog.LogItem l : ShadowLog.getLogsForTag("ssb64.updater")) b.append("\n    ssb64.updater: ").append(l.msg);
        System.out.println(b);
    }
    private void assertLeftToLauncher() {
        assertTrue(gameStarted); assertNull(ShadowAlertDialog.getLatestAlertDialog()); assertEquals(0, sRequests.get());
        assertEquals("Preparing assets…", status.getText().toString());
    }
    private void assertOffersUpdate() {
        AlertDialog d = ShadowAlertDialog.getLatestAlertDialog();
        assertFalse(gameStarted); assertNotNull(d); assertEquals(1, sRequests.get());
        assertEquals("Update available", shadowOf(d).getTitle().toString());
    }
    @Test public void quiver() throws Exception { assertAll = this::assertLeftToLauncher; boot("com.quiverlauncher.app"); }
    @Test public void recompLauncher() throws Exception { assertAll = this::assertLeftToLauncher; boot("com.recomplauncher.app"); }
    @Test public void packageInstaller() throws Exception { assertAll = this::assertOffersUpdate; boot("com.google.android.packageinstaller"); }
    @Test public void updatedByItself() throws Exception { assertAll = this::assertOffersUpdate; boot("dev.lucasliet.battleship.remix"); }
    @Test public void noInstallerRecorded() throws Exception { assertAll = this::assertOffersUpdate; boot(null); }
}
