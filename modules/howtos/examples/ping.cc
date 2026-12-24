#include <string>
#include <iostream>

#include <libcouchbase/couchbase.h>



static 
// tag::ping[]
void ping_callback(lcb_INSTANCE *, int, const lcb_RESPPING *resp)
{
    lcb_STATUS rc = lcb_respping_status(resp);
    if (rc != LCB_SUCCESS) {
        fprintf(stderr, "failed: %s\n", lcb_strerror_short(rc));
    } else {
        const char *json;
        size_t njson;
        lcb_respping_value(resp, &json, &njson);
        while (njson > 1 && json[njson - 1] == '\n') {
            njson--;
        }
        if (njson) {
            printf("%.*s", int(njson), json);
        }
    }
}
// end::ping[]

static
// tag::diagnostics[]
void diagnostics_callback(lcb_INSTANCE *, int, const lcb_RESPDIAG *resp)
{
    lcb_STATUS rc = lcb_respdiag_status(resp);
    if (rc != LCB_SUCCESS) {
        fprintf(stderr, "failed: %s\n", lcb_strerror_short(rc));
    } else {
        const char *json;
        size_t njson;
        lcb_respdiag_value(resp, &json, &njson);
        if (njson) {
            printf("%.*s", int(njson), json);
        }
    }
}
// end::diagnostics[]


static void
check(lcb_STATUS err, const char* msg)
{
    if (err != LCB_SUCCESS) {
        std::cerr << "[ERROR] " << msg << ": " << lcb_strerror_short(err) << "\n";
        exit(EXIT_FAILURE);
    }
}

int
main()
{
    std::string username{ "admin" };
    std::string password{ "password" };
    std::string connection_string{ "couchbase://localhost/travel-sample" };

    lcb_CREATEOPTS* create_options = nullptr;
    check(lcb_createopts_create(&create_options, LCB_TYPE_BUCKET), "build options object for lcb_create in BUCKET mode");
    check(lcb_createopts_credentials(create_options, username.c_str(), username.size(), password.c_str(), password.size()),
          "assign credentials");
    check(lcb_createopts_connstr(create_options, connection_string.c_str(), connection_string.size()), "assign connection string");

    lcb_INSTANCE* instance = nullptr;
    check(lcb_create(&instance, create_options), "create lcb_INSTANCE");
    check(lcb_createopts_destroy(create_options), "destroy options object");
    check(lcb_connect(instance), "schedule connection");
    check(lcb_wait(instance, LCB_WAIT_DEFAULT), "wait for connection");
    check(lcb_get_bootstrap_status(instance), "check bootstrap status");

    // tag::ping-call[]
    lcb_install_callback(instance, LCB_CALLBACK_PING, reinterpret_cast<lcb_RESPCALLBACK>(ping_callback));

    lcb_CMDPING *cmd;
    lcb_cmdping_create(&cmd);
    lcb_cmdping_kv(cmd, true);
    lcb_cmdping_query(cmd, true);
    // Return the report as JSON: enable, pretty print, include error details
    lcb_cmdping_encode_json(cmd, true, true, true);

    check(lcb_ping(instance, nullptr, cmd), "schedule ping");
    lcb_cmdping_destroy(cmd);
    lcb_wait(instance, LCB_WAIT_DEFAULT);
    // end::ping-call[]

    // tag::diagnostics-call[]
    lcb_install_callback(instance, LCB_CALLBACK_DIAG, reinterpret_cast<lcb_RESPCALLBACK>(diagnostics_callback));

    lcb_CMDDIAG *diag_cmd;
    lcb_cmddiag_create(&diag_cmd);
    lcb_cmddiag_prettify(diag_cmd, true);

    check(lcb_diag(instance, nullptr, diag_cmd), "get diagnostics");
    lcb_cmddiag_destroy(diag_cmd);
    // end::diagnostics-call[]

    lcb_destroy(instance);

    return 0;
}
