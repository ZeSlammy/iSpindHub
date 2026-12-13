// Supports Settings Page

var posted = false;
var unloadingState = false;
var loaded = 0; // Hold data load status
var numReq = 2; // Number of JSON required

// Tab tracking
var previousTab = "";
var currentTab = "";

// Handle unloading page while making a getJSON call
$(window).bind("beforeunload", function() {
    unloadingState = true;
});

function loadHash() { // Link to tab via hash value
    var url = document.location.toString();
    if (url.match('#')) {
        $('.nav-tabs a[href="#' + url.split('#')[1] + '"]').tab('show');
    }

    // Change hash for page-reload
    $('.nav-tabs a').on('shown.bs.tab', function(e) {
        window.location.hash = e.target.hash;
    });
}

function populatePage() {
    $(document).tooltip({
        'selector': '[data-toggle=tooltip]',
        'toggleEnabled': true
    });
    loadHash();
    populateForm();
    loadThisVersion();
    loadTab();
    pollComplete();
}

function loadTab() {
    // Javascript to enable linking to tab
    var url = document.location.toString();
    if (url.match('#')) {
        $('.nav-tabs a[href="#' + url.split('#')[1] + '"]').tab('show');
    }

    // Change hash for page-reload
    $('.nav-tabs a').on('shown.bs.tab', function(e) {
        window.location.hash = e.target.hash;
    });
}

function loadThisVersion() { // Get current parameters
    var thisVersionJson = "/thisVersion/";
    var thisVersion = $.getJSON(thisVersionJson, function () {
    })
        .done(function (thisVersion) {
            try {
                $('#thisVersion').text(thisVersion.version);
            }
            catch {
                if (!unloadingState) {
                    $('#thisVersion').text("Error parsing.");
                }
            }
        })
        .fail(function () {
            if (!unloadingState) {
                $('#thisVersion').text("Error loading.");
            }
        })
        .always(function () {
            // Can post-process here
            if (loaded < numReq) {
                loaded++;
            }
            if (typeof callback == "function") {
                callback();
            }
        });
}

function populateForm() { // Get current parameters
    var url = "/config/";
    var config = $.getJSON(url, function() {})
        .done(function(config) {
            try {
                $('#mdnsid').val(config.hostname);
                $('#ispindhubname').val(config.ispindhub.name);
                $('#ispindhubTZInfo').val(config.ispindhub.TZ);
                var savedTZ = config.ispindhub.TZ;
                var $tzSelect = $('#ispindhubTZ');
                $tzSelect.empty();
                var tzNames = moment.tz.names();
                for (var i = 0; i < tzNames.length; i++) {
                    var abbr = moment.tz.zone(tzNames[i]).abbr(Date.now());
                    var opt = $('<option>').val(tzNames[i]).text(abbr + ' - ' + tzNames[i]);
                    if (tzNames[i] === savedTZ) { opt.prop('selected', true); }
                    $tzSelect.append(opt);
                }
                $('#ispindhubDST').val(config.ispindhub.dst_offset);
                $('#urltargeturl').val(config.urltarget.url);
                $('#urlfreq').val(config.urltarget.freq);
                $('#brewersfriendkey').val(config.brewersfriend.key);
                $('#brewersfriendfreq').val(config.brewersfriend.freq);
                $('#brewfatherkey').val(config.brewfather.key);
                $('#brewfatherfreq').val(config.brewfather.freq);
                $('#apssid').val(config.apconfig.ssid);
                $('#appassphrase').val(config.apconfig.passphrase);
                $('#fermentrackurl').val(config.fermentrack.url);
                $('#fermentrackfreq').val(config.fermentrack.freq);
                $('#bierbotkey').val(config.bierbot.key);
                $('#bierbotfreq').val(config.bierbot.freq);
                $.getJSON('/config/mqtt/', function(m) {
                    $('#mqtthost').val(m.host);
                    $('#mqttport').val(m.port);
                    $('#mqttuser').val(m.user);
                    $('#mqttpass').val(m.pass);
                    $('#mqtttopic').val(m.topic);
                    $('#mqttfreq').val(m.freq);
                    $('#mqtthadiscovery').prop('checked', m.hadiscovery);
                });
                loadTemplates(config.ispindhub.screen_template || 'korev');
            } catch {
                if (!unloadingState) {
                    alert("Unable to parse configuration data.");
                }
            }
        })
        .fail(function() {
            if (!unloadingState) {
                alert("Unable to retrieve configuration data.");
            }
        })
        .always(function() {
            // Can post-process here
        });
}

function loadTemplates(selected) { // Populate template dropdown from device
    $.getJSON('/templates/', function() {})
        .done(function(templates) {
            var $sel = $('#screentemplate');
            $sel.empty();
            for (var i = 0; i < templates.length; i++) {
                var opt = $('<option></option>').val(templates[i]).text(templates[i]);
                if (templates[i] === selected) opt.attr('selected', true);
                $sel.append(opt);
            }
            if (templates.length === 0) {
                $sel.append('<option value="">No templates found</option>');
            }
        })
        .fail(function() {
            if (!unloadingState) {
                $('#screentemplate').append('<option value="">Error loading templates</option>');
            }
        });
}

function uploadTemplate() { // Upload a new template JSON file to the device
    var input = document.getElementById('templatefile');
    if (!input.files || !input.files.length) {
        alert("Please select a .json file to upload.");
        return;
    }
    var formData = new FormData();
    formData.append('file', input.files[0]);
    $.ajax({
        url: '/templates/upload/',
        type: 'POST',
        data: formData,
        processData: false,
        contentType: false,
        success: function() {
            input.value = '';
            loadTemplates($('#screentemplate').val());
            alert("Template uploaded successfully.");
        },
        error: function() {
            alert("Template upload failed.");
        }
    });
}


function pollComplete() { // Poll to see if entire page is loaded
    if (loaded == numReq) {
        posted = true;
        // finishPage();
    } else {
        setTimeout(pollComplete, 300); // try again in 300 milliseconds
    }
}

// POST Handlers:

function processPost(obj) {
    posted = false;
    event.preventDefault();
    hashLoc = window.location.hash;
    console.log(hashLoc);
    var $form = $(obj);
    url = $form.attr("action");

    $("button[id='submitSettings']").prop('disabled', true);
    $("button[id='submitSettings']").html('<i class="fa fa-spinner fa-spin"></i> Updating');

    // Switch here for hashLoc
    switch (hashLoc) {
        case "#ispindhub":
            processiSpindHubPost(url, obj);
            break;
        case "#temperature":
            processTemperaturePost(url, obj);
            break;
        case "#urltarget":
            processURLTargetPost(url, obj);
            break;
        case "#brewpiles":
            processBPiLessPost(url, obj);
            break;
        case "#brewersfriend":
            processBrewersFriendPost(url, obj);
            break;
        case "#brewfather":
            processBrewfatherPost(url, obj);
            break;
        case "#thingspeak":
            processThingSpeakPost(url, obj, 8);
            break;
        case "#apconfig":
            processApConfigPost(url, obj);
            break;
        case "#fermentrack":
            processFermentrackPost(url, obj);
            break;
        case "#bierbot":
            processBierBotPost(url, obj);
            break;
        case "#mqtt":
            processMqttPost(url, obj);
            break;
        case "#display":
            processTemplatePost(url, obj);
            break;
        default:
            // Unknown hash location passed
            break;
    }
    buttonClearDelay();
}

function buttonClearDelay() { // Poll to see if entire page is loaded
    if (posted) {
        $("button[id='submitSettings']").prop('disabled', false);
        $("button[id='submitSettings']").html('Update');
        posted = false;
    } else {
        setTimeout(buttonClearDelay, 500); // try again in 300 milliseconds
    }
}

function processiSpindHubPost(url, obj) {
    // Handle Controller settings posts

    // Get form data
    var $form = $(obj),
        ispindhubname = $form.find("input[name='ispindhubname']").val();
        ispindhubTZ = $form.find("select[name='ispindhubTZ'").val();
        ispindhubDST = $form.find("select[name='ispindhubDST'").val();

    // Process post
    data = {
        ispindhubname: ispindhubname,
        ispindhubTZ : ispindhubTZ,
        ispindhubDST : ispindhubDST
    };
    postData(url, data);
}


function processURLTargetPost(url, obj) {
    // Handle URL target posts

    // Get form data
    var $form = $(obj),
        urltargeturl = $form.find("input[name='urltargeturl']").val(),
        urlfreq = $form.find("input[name='urlfreq']").val();

    // Process post
    data = {
        urltargeturl: urltargeturl,
        urlfreq: urlfreq
    };
    postData(url, data);
}

function processBPiLessPost(url, obj) {
    // Handle URL target posts

    // Get form data
    var $form = $(obj),
        urltargeturl = $form.find("input[name='bpilessurl']").val(),
        urlfreq = $form.find("input[name='bpilessfreq']").val();

    // Process post
    data = {
        urltargeturl: urltargeturl,
        urlfreq: urlfreq
    };
    postData(url, data);
}

function processBrewersFriendPost(url, obj) {
    // Handle Brewer's Friend target posts

    // Get form data
    var $form = $(obj),
        brewersfriendkey = $form.find("input[name='brewersfriendkey']").val(),
        brewersfriendfreq = $form.find("input[name='brewersfriendfreq']").val();

    // Process post
    data = {
        brewersfriendkey: brewersfriendkey,
        brewersfriendfreq: brewersfriendfreq
    };
    postData(url, data);
}

function processBrewfatherPost(url, obj) {
    // Handle Brewfather target posts

    // Get form data
    var $form = $(obj),
        brewfatherkey = $form.find("input[name='brewfatherkey']").val(),
        brewfatherfreq = $form.find("input[name='brewfatherfreq']").val();

    // Process post
    data = {
        brewfatherkey: brewfatherkey,
        brewfatherfreq: brewfatherfreq
    };
    postData(url, data);
}

function processThingSpeakPost(url, obj) {
    // Handle ThingSpeak target posts

    // Get form data
    var $form = $(obj),
        thingspeakchannel = $form.find("input[name='thingspeakchannel']").val(),
        thingspeakkey = $form.find("input[name='thingspeakkey']").val();
    thingspeakfreq = $form.find("input[name='thingspeakfreq']").val();

    // Process post
    data = {
        thingspeakchannel: thingspeakchannel,
        thingspeakkey: thingspeakkey,
        thingspeakfreq: thingspeakfreq
    };
    postData(url, data);
}

function processApConfigPost(url, obj) {
    // Handle AP Config posts

    // Get form data
    var $form = $(obj),
        apssid = $form.find("input[name='apssid']").val(),
        appassphrase = $form.find("input[name='appassphrase']").val();

    // Process post
    data = {
        apssid: apssid,
        appassphrase: appassphrase
    };
    postData(url, data);
}

function processFermentrackPost(url, obj) {
    // Handle Fermentrack target posts

    // Get form data
    var $form = $(obj),
        fermentrackurl = $form.find("input[name='fermentrackurl']").val(),
        fermentrackfreq = $form.find("input[name='fermentrackfreq']").val();

    // Process post
    data = {
        fermentrackurl: fermentrackurl,
        fermentrackfreq: fermentrackfreq
    };
    postData(url, data);
}

function processTemplatePost(url, obj) {
    // Handle display template selection posts
    var $form = $(obj),
        screentemplate = $form.find("select[name='screentemplate']").val();
    data = { screentemplate: screentemplate };
    postData(url, data);
}

function processBierBotPost(url, obj) {
    // Handle BierBot target posts

    // Get form data
    var $form = $(obj),
        bierbotkey = $form.find("input[name='bierbotkey']").val(),
        bierbotfreq = $form.find("input[name='bierbotfreq']").val();

    // Process post
    data = {
        bierbotkey: bierbotkey,
        bierbotfreq: bierbotfreq
    };
    postData(url, data);
}

function processMqttPost(url, obj) {
    // Handle MQTT posts
    var $form = $(obj);
    data = {
        mqtthost: $form.find("input[name='mqtthost']").val(),
        mqttport: $form.find("input[name='mqttport']").val(),
        mqttuser: $form.find("input[name='mqttuser']").val(),
        mqttpass: $form.find("input[name='mqttpass']").val(),
        mqtttopic: $form.find("input[name='mqtttopic']").val(),
        mqttfreq: $form.find("input[name='mqttfreq']").val(),
        mqtthadiscovery: $form.find("input[name='mqtthadiscovery']").is(':checked') ? "true" : "false"
    };
    postData(url, data);
}

function postData(url, data, newpage = false, newdata = false, callback = null) {
    var loadNew = (newpage.length > 0);
    $.ajax({
        url: url,
        type: 'POST',
        data: data,
        success: function(data) {
            // No alert
        },
        error: function(data) {
            alert("Settings update failed.");
        },
        complete: function(data) {
            if (loadNew) {
                window.location.href = newpage;
            } else if (newdata) {
                repopulatePage(true);
            }
            posted = true;
            if (typeof callback == "function") {
                callback();
            }
        }
    });
}