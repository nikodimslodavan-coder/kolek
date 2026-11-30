package com.kolek.diamond;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.pm.PackageManager;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;

import com.google.android.gms.nearby.Nearby;
import com.google.android.gms.nearby.connection.AdvertisingOptions;
import com.google.android.gms.nearby.connection.ConnectionInfo;
import com.google.android.gms.nearby.connection.ConnectionLifecycleCallback;
import com.google.android.gms.nearby.connection.ConnectionResolution;
import com.google.android.gms.nearby.connection.ConnectionsClient;
import com.google.android.gms.nearby.connection.ConnectionsStatusCodes;
import com.google.android.gms.nearby.connection.DiscoveredEndpointInfo;
import com.google.android.gms.nearby.connection.DiscoveryOptions;
import com.google.android.gms.nearby.connection.EndpointDiscoveryCallback;
import com.google.android.gms.nearby.connection.Payload;
import com.google.android.gms.nearby.connection.PayloadCallback;
import com.google.android.gms.nearby.connection.PayloadTransferUpdate;
import com.google.android.gms.nearby.connection.Strategy;

import org.libsdl.app.SDLActivity;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/**
 * Мост между игрой на C++ и Google Nearby Connections.
 *
 * <p>Хост рекламирует лобби ({@code startHosting}), клиенты ищут его
 * ({@code startDiscovery}) и подключаются. Все вызовы Play Services
 * выполняются в главном потоке Android; события складываются в очередь
 * нативной части через {@link #nativeEvent(int, String, byte[])}.</p>
 */
public final class NearbyBridge {
    private static final String TAG = "KolekNearby";

    /** Уникальный идентификатор сервиса. Должен совпадать на всех устройствах. */
    private static final String SERVICE_ID = "com.kolek.diamond/coop/v1";

    static final int PERMISSION_REQUEST = 4192;

    // Типы событий должны совпадать с kolek::NetEventType в src/net/net.h.
    private static final int EV_FOUND = 1;
    private static final int EV_LOST = 2;
    private static final int EV_CONNECTED = 3;
    private static final int EV_DISCONNECTED = 4;
    private static final int EV_PAYLOAD = 5;
    private static final int EV_ERROR = 6;
    private static final int EV_HOST_STARTED = 7;
    private static final int EV_DISCOVERY_STARTED = 8;
    private static final int EV_STOPPED = 9;
    private static final int EV_CONNECTION_INIT = 10;
    private static final int EV_PERMISSIONS_GRANTED = 11;

    private static final Handler MAIN = new Handler(Looper.getMainLooper());

    private static Context appContext;
    private static ConnectionsClient client;
    /** Имя, которое увидят другие устройства при подключении. */
    private static String localName = "ИГРОК";

    private static final Set<String> connected = new HashSet<>();
    private static final Set<String> connecting = new HashSet<>();

    private NearbyBridge() {
    }

    /** Вызывается из KolekActivity.onCreate(). */
    public static void init(Context context) {
        if (context == null) return;
        appContext = context.getApplicationContext();
        if (client == null) {
            client = Nearby.getConnectionsClient(appContext);
        }
    }

    // ------------------------------------------------------------------
    //  Разрешения
    // ------------------------------------------------------------------

    private static List<String> requiredPermissions() {
        List<String> list = new ArrayList<>();
        if (Build.VERSION.SDK_INT >= 31 /* Android 12 */) {
            list.add(Manifest.permission.BLUETOOTH_SCAN);
            list.add(Manifest.permission.BLUETOOTH_ADVERTISE);
            list.add(Manifest.permission.BLUETOOTH_CONNECT);
        } else {
            // На Android 11 и ниже Nearby ищет устройства через Wi-Fi
            // и требует геолокацию.
            list.add(Manifest.permission.ACCESS_FINE_LOCATION);
        }
        if (Build.VERSION.SDK_INT >= 33 /* Android 13 */) {
            list.add(Manifest.permission.NEARBY_WIFI_DEVICES);
        }
        return list;
    }

    public static boolean hasPermissions() {
        if (Build.VERSION.SDK_INT < 23 /* Android 6.0 */) return true;
        Context ctx = appContext;
        if (ctx == null) {
            ctx = SDLActivity.getContext();
            if (ctx == null) return false;
        }
        for (String permission : requiredPermissions()) {
            if (ctx.checkSelfPermission(permission) != PackageManager.PERMISSION_GRANTED) {
                return false;
            }
        }
        return true;
    }

    public static void requestPermissions() {
        if (Build.VERSION.SDK_INT < 23 /* Android 6.0 */) return;
        runOnUi(() -> {
            Context ctx = SDLActivity.getContext();
            if (!(ctx instanceof Activity)) {
                postText(EV_ERROR, "", "НЕТ ДОСТУПА К АКТИВНОСТИ");
                return;
            }
            List<String> missing = new ArrayList<>();
            for (String permission : requiredPermissions()) {
                if (ctx.checkSelfPermission(permission) != PackageManager.PERMISSION_GRANTED) {
                    missing.add(permission);
                }
            }
            if (missing.isEmpty()) {
                return;
            }
            ((Activity) ctx).requestPermissions(
                    missing.toArray(new String[0]), PERMISSION_REQUEST);
        });
    }

    /** Вызывается из KolekActivity.onRequestPermissionsResult(). */
    public static void onRequestPermissionsResult(int requestCode,
                                                 String[] permissions,
                                                 int[] grantResults) {
        if (requestCode != PERMISSION_REQUEST) return;
        boolean granted = grantResults != null && grantResults.length > 0;
        if (granted) {
            for (int result : grantResults) {
                if (result != PackageManager.PERMISSION_GRANTED) {
                    granted = false;
                    break;
                }
            }
        }
        if (granted) {
            // Игра сама повторит действие (создать/найти лобби), ради
            // которого открывался диалог разрешений.
            postEvent(EV_PERMISSIONS_GRANTED, "", null);
        } else {
            postText(EV_ERROR, "", "НУЖНЫ РАЗРЕШЕНИЯ ДЛЯ ПОИСКА УСТРОЙСТВ");
        }
    }

    // ------------------------------------------------------------------
    //  Реклама и поиск
    // ------------------------------------------------------------------

    public static void startHosting(String advertisedName) {
        final String name = (advertisedName == null || advertisedName.isEmpty())
                ? "КОЛЯН" : advertisedName;
        runOnUi(() -> {
            if (client == null) return;
            stopAdvertisingInternal();
            stopDiscoveryInternal();
            localName = name;

            AdvertisingOptions options = new AdvertisingOptions.Builder()
                    .setStrategy(Strategy.P2P_STAR)
                    .build();

            client.startAdvertising(name, SERVICE_ID, lifecycleCallback, options)
                    .addOnSuccessListener(unused -> postEvent(EV_HOST_STARTED, "", null))
                    .addOnFailureListener(error -> {
                        Log.w(TAG, "startAdvertising failed", error);
                        postText(EV_ERROR, "", "НЕ УДАЛОСЬ СОЗДАТЬ ЛОББИ");
                    });
        });
    }

    public static void startDiscovery() {
        runOnUi(() -> {
            if (client == null) return;
            stopAdvertisingInternal();
            stopDiscoveryInternal();

            DiscoveryOptions options = new DiscoveryOptions.Builder()
                    .setStrategy(Strategy.P2P_STAR)
                    .build();
            client.startDiscovery(SERVICE_ID, discoveryCallback, options)
                    .addOnSuccessListener(unused ->
                            postEvent(EV_DISCOVERY_STARTED, "", null))
                    .addOnFailureListener(error -> {
                        Log.w(TAG, "startDiscovery failed", error);
                        postText(EV_ERROR, "", "НЕ УДАЛОСЬ НАЧАТЬ ПОИСК");
                    });
        });
    }

    public static void stopAdvertising() {
        runOnUi(NearbyBridge::stopAdvertisingInternal);
    }

    public static void stopDiscovery() {
        runOnUi(NearbyBridge::stopDiscoveryInternal);
    }

    public static void stopAll() {
        runOnUi(() -> {
            stopAdvertisingInternal();
            stopDiscoveryInternal();
            if (client != null) {
                client.stopAllEndpoints();
            }
            connected.clear();
            connecting.clear();
            postEvent(EV_STOPPED, "", null);
        });
    }

    private static void stopAdvertisingInternal() {
        if (client != null) client.stopAdvertising();
    }

    private static void stopDiscoveryInternal() {
        if (client != null) client.stopDiscovery();
    }

    public static void connect(String endpointId) {
        if (endpointId == null || endpointId.isEmpty()) return;
        runOnUi(() -> {
            if (client == null) return;
            connecting.add(endpointId);
            // requestConnection(name, endpointId, ...): первым аргументом
            // уходит имя нашего устройства, которое увидит хост в
            // onConnectionInitiated, вторым — id найденного хоста.
            client.requestConnection(localName, endpointId, lifecycleCallback)
                    .addOnFailureListener(error -> {
                        Log.w(TAG, "requestConnection failed", error);
                        connecting.remove(endpointId);
                        postEvent(EV_DISCONNECTED, endpointId, null);
                    });
        });
    }

    public static void disconnect(String endpointId) {
        if (endpointId == null) return;
        runOnUi(() -> {
            if (client != null) client.disconnectFromEndpoint(endpointId);
            connected.remove(endpointId);
            connecting.remove(endpointId);
        });
    }

    // ------------------------------------------------------------------
    //  Передача данных
    // ------------------------------------------------------------------

    public static void sendTo(String endpointId, byte[] data) {
        if (endpointId == null || data == null) return;
        runOnUi(() -> {
            if (client == null || !connected.contains(endpointId)) return;
            client.sendPayload(endpointId, Payload.fromBytes(data));
        });
    }

    public static void sendAll(byte[] data) {
        if (data == null) return;
        runOnUi(() -> {
            if (client == null || connected.isEmpty()) return;
            for (String endpointId : connected) {
                client.sendPayload(endpointId, Payload.fromBytes(data));
            }
        });
    }

    // ------------------------------------------------------------------
    //  Callbacks
    // ------------------------------------------------------------------

    private static final ConnectionLifecycleCallback lifecycleCallback =
            new ConnectionLifecycleCallback() {
        @Override
        public void onConnectionInitiated(String endpointId, ConnectionInfo info) {
            postEvent(EV_CONNECTION_INIT, endpointId,
                    (info == null || info.getEndpointName() == null)
                            ? null
                            : info.getEndpointName().getBytes(StandardCharsets.UTF_8));
            if (client != null) {
                client.acceptConnection(endpointId, payloadCallback);
            }
        }

        @Override
        public void onConnectionResult(String endpointId, ConnectionResolution result) {
            connecting.remove(endpointId);
            boolean ok = result != null && result.getStatus() != null &&
                    result.getStatus().getStatusCode() == ConnectionsStatusCodes.STATUS_OK;
            if (ok) {
                connected.add(endpointId);
                postEvent(EV_CONNECTED, endpointId, null);
            } else {
                postEvent(EV_DISCONNECTED, endpointId, null);
            }
        }

        @Override
        public void onDisconnected(String endpointId) {
            connected.remove(endpointId);
            connecting.remove(endpointId);
            postEvent(EV_DISCONNECTED, endpointId, null);
        }
    };

    private static final EndpointDiscoveryCallback discoveryCallback =
            new EndpointDiscoveryCallback() {
        @Override
        public void onEndpointFound(String endpointId, DiscoveredEndpointInfo info) {
            postEvent(EV_FOUND, endpointId,
                    (info == null || info.getEndpointName() == null)
                            ? null
                            : info.getEndpointName().getBytes(StandardCharsets.UTF_8));
        }

        @Override
        public void onEndpointLost(String endpointId) {
            postEvent(EV_LOST, endpointId, null);
        }
    };

    private static final PayloadCallback payloadCallback = new PayloadCallback() {
        @Override
        public void onPayloadReceived(String endpointId, Payload payload) {
            if (payload == null || payload.getType() != Payload.Type.BYTES) return;
            byte[] bytes = payload.asBytes();
            if (bytes == null) return;
            postEvent(EV_PAYLOAD, endpointId, bytes);
        }

        @Override
        public void onPayloadTransferUpdate(String endpointId,
                                            PayloadTransferUpdate update) {
            // Файлы и потоки не используются: игра шлёт только короткие
            // текстовые команды отдельными байтовыми пакетами.
        }
    };

    // ------------------------------------------------------------------
    //  Вспомогательное
    // ------------------------------------------------------------------

    private static void runOnUi(Runnable action) {
        if (Looper.myLooper() == Looper.getMainLooper()) {
            action.run();
        } else {
            MAIN.post(action);
        }
    }

    private static void postEvent(int type, String endpoint, byte[] data) {
        nativeEvent(type, endpoint, data);
    }

    private static void postText(int type, String endpoint, String text) {
        nativeEvent(type, endpoint,
                text == null ? null : text.getBytes(StandardCharsets.UTF_8));
    }

    /** Реализован в src/net/net_android.cpp. */
    private static native void nativeEvent(int type, String endpoint, byte[] data);
}
