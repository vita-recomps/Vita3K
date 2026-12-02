package io.github.vitarecomps.frontend;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.res.Resources;
import android.os.LocaleList;
import android.util.Log;

import org.json.JSONObject;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/** Installer UI only. The game and its in-game settings have their own language choices. */
final class SetupLanguage {
    private static final String PREFS = "setup_language", KEY = "selection";
    private static final List<String> LANGUAGES = Arrays.asList(
        "en", "fr", "es", "de", "it", "pt-BR", "zh-Hant", "zh-Hans", "ko", "ru", "ja");
    private static final Pattern FIELD = Pattern.compile("\\{([a-z_]+)\\}");
    private final SharedPreferences prefs;
    private final JSONObject names;
    private final JSONObject catalog;
    private final String detected;
    private String selection;

    SetupLanguage(Context context) {
        prefs = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        JSONObject data = new JSONObject();
        try (InputStream in = context.getAssets().open("setup_strings.json");
             ByteArrayOutputStream out = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[8192];
            for (int count; (count = in.read(buffer)) != -1; )
                out.write(buffer, 0, count);
            data = new JSONObject(new String(out.toByteArray(), StandardCharsets.UTF_8));
        } catch (Exception error) {
            // Standalone builds without the kit still have the English text at each call site.
            Log.d("SetupLanguage", "Setup translation catalogue unavailable", error);
        }
        names = data.optJSONObject("languages");
        catalog = data.optJSONObject("strings");
        String saved = prefs.getString(KEY, "auto");
        selection = choices().contains(saved) ? saved : "auto";
        LocaleList locales = Resources.getSystem().getConfiguration().getLocales();
        String system = "en";
        for (int i = 0; i < locales.size(); i++) {
            String match = matchLanguage(locales.get(i));
            if (match != null && available(match)) {
                system = match;
                break;
            }
        }
        detected = system;
    }

    static String matchLanguage(Locale locale) {
        String language = locale.getLanguage();
        if ("zh".equals(language)) {
            String script = locale.getScript();
            if ("Hant".equals(script))
                return "zh-Hant";
            if ("Hans".equals(script))
                return "zh-Hans";
            return Arrays.asList("TW", "HK", "MO").contains(locale.getCountry()) ? "zh-Hant" : "zh-Hans";
        }
        if ("pt".equals(language))
            return "pt-BR";
        return LANGUAGES.contains(language) ? language : null;
    }

    private boolean available(String language) {
        return "en".equals(language) || (catalog != null && catalog.has(language));
    }

    List<String> choices() {
        List<String> choices = new ArrayList<>();
        choices.add("auto");
        for (String language : LANGUAGES)
            if (available(language))
                choices.add(language);
        return choices;
    }

    String label(String language) {
        if ("auto".equals(language))
            return text("system_language", "System default");
        return names == null ? "English" : names.optString(language, language);
    }

    String selection() {
        return selection;
    }

    void select(String language) {
        selection = language;
        prefs.edit().putString(KEY, language).apply();
    }

    String effectiveLanguage() {
        return "auto".equals(selection) ? detected : selection;
    }

    String text(String key, String english, Object... fields) {
        JSONObject strings = catalog == null ? null : catalog.optJSONObject(effectiveLanguage());
        String template = strings == null ? english : strings.optString(key, english);
        if (fields.length == 0)
            return template;
        // Substitute once; a filename containing a placeholder stays literal.
        Matcher matcher = FIELD.matcher(template);
        StringBuffer result = new StringBuffer();
        while (matcher.find()) {
            String value = matcher.group();
            for (int i = 0; i < fields.length; i += 2) {
                if (matcher.group(1).equals(fields[i])) {
                    value = String.valueOf(fields[i + 1]);
                    break;
                }
            }
            matcher.appendReplacement(result, Matcher.quoteReplacement(value));
        }
        matcher.appendTail(result);
        return result.toString();
    }
}
