package tiny.tree;
import android.app.Activity; import android.content.*; import android.hardware.*; import android.net.wifi.WifiManager; import android.os.*; import android.view.*; import android.webkit.*;
import java.net.*; import java.nio.charset.StandardCharsets; import java.util.*; import java.util.concurrent.*;

/** The small Android part: shows the game page and gives it motion, buzz, battery, saves and the Wi-Fi for tree battles. */
public class Main extends Activity implements SensorEventListener {
  static final int PORT = 47474, BIGGEST = 8000;
  WebView web; SensorManager sensors; SharedPreferences saves;
  volatile float ax, ay, az = 1, turn; volatile boolean moves; volatile DatagramSocket sock;
  final ConcurrentLinkedQueue<String> heard = new ConcurrentLinkedQueue<>(); final ExecutorService sender = Executors.newSingleThreadExecutor(); WifiManager.MulticastLock lock;

  @Override public void onCreate(Bundle b) {
    super.onCreate(b); saves = getSharedPreferences("tree", 0); sensors = (SensorManager) getSystemService(SENSOR_SERVICE);
    getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
    if (Build.VERSION.SDK_INT >= 28) { WindowManager.LayoutParams p = getWindow().getAttributes(); p.layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES; getWindow().setAttributes(p); }
    web = new WebView(this); WebSettings s = web.getSettings(); s.setJavaScriptEnabled(true); s.setMediaPlaybackRequiresUserGesture(false); s.setBlockNetworkLoads(true); s.setTextZoom(100);
    if ((getApplicationInfo().flags & android.content.pm.ApplicationInfo.FLAG_DEBUGGABLE) != 0) WebView.setWebContentsDebuggingEnabled(true);
    web.setWebViewClient(new WebViewClient() { @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest r) { return true; } });
    web.setHapticFeedbackEnabled(false); web.addJavascriptInterface(new Bridge(), "Phone"); setContentView(web); web.loadUrl("file:///android_asset/index.html");
  }
  @Override public void onWindowFocusChanged(boolean f) { super.onWindowFocusChanged(f); if (f) full(); }
  void full() {
    if (Build.VERSION.SDK_INT >= 30) { getWindow().setDecorFitsSystemWindows(false); WindowInsetsController c = getWindow().getInsetsController(); if (c != null) { c.hide(WindowInsets.Type.systemBars()); c.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE); } }
    else getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
  }
  @Override public void onResume() { super.onResume(); web.onResume(); for (int t : new int[]{Sensor.TYPE_ACCELEROMETER, Sensor.TYPE_GYROSCOPE}) { Sensor q = sensors.getDefaultSensor(t); if (q != null) sensors.registerListener(this, q, SensorManager.SENSOR_DELAY_GAME); } }
  @Override public void onPause() { super.onPause(); web.onPause(); sensors.unregisterListener(this); }
  @Override public void onDestroy() { quiet(); sender.shutdown(); web.destroy(); super.onDestroy(); }
  @Override public void onBackPressed() { web.evaluateJavascript("backKey()", r -> { if (!"true".equals(r)) moveTaskToBack(true); }); }
  @Override public void onSensorChanged(SensorEvent e) {
    float x = e.values[0], y = e.values[1], z = e.values[2];
    if (e.sensor.getType() == Sensor.TYPE_ACCELEROMETER) { ax = x / 9.81f; ay = y / 9.81f; az = z / 9.81f; moves = true; } else turn = (float) Math.toDegrees(Math.sqrt(x * x + y * y + z * z));
  }
  @Override public void onAccuracyChanged(Sensor s, int a) {}

  synchronized void listen() {
    if (sock != null) return;
    try {
      WifiManager w = (WifiManager) getApplicationContext().getSystemService(WIFI_SERVICE); lock = w.createMulticastLock("tree"); lock.acquire();
      DatagramSocket s = new DatagramSocket(null); s.setReuseAddress(true); s.setBroadcast(true); s.bind(new InetSocketAddress(PORT)); sock = s;
      new Thread(() -> { byte[] b = new byte[BIGGEST]; while (!s.isClosed()) try { DatagramPacket p = new DatagramPacket(b, b.length); s.receive(p); String t = new String(b, 0, p.getLength(), StandardCharsets.UTF_8); if (p.getLength() < BIGGEST && t.startsWith("{\"k\":\"TTB1\"") && t.indexOf('\n') < 0 && heard.size() < 40) heard.add(t); } catch (Exception e) { if (!s.isClosed()) SystemClock.sleep(200); } }).start();
    } catch (Exception e) { quiet(); }
  }
  synchronized void quiet() { if (sock != null) sock.close(); sock = null; if (lock != null && lock.isHeld()) lock.release(); lock = null; heard.clear(); }
  static List<InetAddress> everyone() {   // the broadcast address of each network the phone is on, so a hotspot works too
    List<InetAddress> l = new ArrayList<>();
    try { for (NetworkInterface n : Collections.list(NetworkInterface.getNetworkInterfaces())) if (n.isUp() && !n.isLoopback() && !n.isPointToPoint()) for (InterfaceAddress a : n.getInterfaceAddresses()) if (a.getBroadcast() != null) l.add(a.getBroadcast()); } catch (Exception e) { }
    return l;
  }

  class Bridge {
    @JavascriptInterface public String get(String k) { return saves.getString(k, null); }
    @JavascriptInterface public void put(String k, String v) { if (v == null) saves.edit().remove(k).apply(); else saves.edit().putString(k, v).apply(); }
    @JavascriptInterface public String motion() { return (moves ? 1 : 0) + "," + ax + "," + ay + "," + az + "," + turn; }
    @JavascriptInterface public int battery() { return ((BatteryManager) getSystemService(BATTERY_SERVICE)).getIntProperty(BatteryManager.BATTERY_PROPERTY_CAPACITY); }
    @JavascriptInterface public void buzz(int ms) { Vibrator v = (Vibrator) getSystemService(VIBRATOR_SERVICE); if (v != null && v.hasVibrator()) v.vibrate(VibrationEffect.createOneShot(Math.max(1, Math.min(ms, 400)), VibrationEffect.DEFAULT_AMPLITUDE)); }
    @JavascriptInterface public void air(boolean on) { if (on) listen(); else quiet(); }
    @JavascriptInterface public void shout(String m) { DatagramSocket s = sock; if (s == null) return; byte[] b = m.getBytes(StandardCharsets.UTF_8); sender.execute(() -> { for (InetAddress a : everyone()) try { s.send(new DatagramPacket(b, b.length, a, PORT)); } catch (Exception e) { } }); }
    @JavascriptInterface public String hear() { StringBuilder o = new StringBuilder(); String t; while ((t = heard.poll()) != null) o.append(o.length() > 0 ? "\n" : "").append(t); return o.toString(); }
    @JavascriptInterface public void ask(String title, String now) { runOnUiThread(() -> {   // a small box to type a name in
      android.widget.EditText t = new android.widget.EditText(Main.this); t.setText(now); t.setSingleLine(true); t.setSelectAllOnFocus(true); t.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(10)});
      new android.app.AlertDialog.Builder(Main.this).setTitle(title).setView(t).setPositiveButton("OK", (d, w) -> web.evaluateJavascript("window.answered && answered(" + org.json.JSONObject.quote(t.getText().toString()) + ")", null)).show();
    }); }
    @JavascriptInterface public void sleep() { new Handler(Looper.getMainLooper()).postDelayed(() -> moveTaskToBack(true), 420); }
  }
}
