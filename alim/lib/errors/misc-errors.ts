// noinspection JSUnusedGlobalSymbols

import { AlimError } from "@/lib/errors/errors";

export class DeviceNoAssignedCSP extends AlimError {
  constructor() {
    super(
      "This device does not have a CSP assigned. Assign a Common Schedule Profile from the ALIM Dashboard.",
      "00-001",
      404
    );
    this.name = "DeviceNoAssignedCSP";
  }
}

export class MalformedRequestBody extends AlimError {
  constructor() {
    super(
      "The request body was malformed. Check the request body and try again.",
      "00-002",
      400
    );
    this.name = "MalformedRequestBody";
  }
}

export class RequestSchemaViolation extends AlimError {
  constructor(zod_message?: string) {
    super(
      `The request body did not conform to the expected schema.${zod_message ? ` Details: ${zod_message}` : ""}`,
      "00-003",
      400
    );
    this.name = "RequestSchemaViolation";
  }
}
