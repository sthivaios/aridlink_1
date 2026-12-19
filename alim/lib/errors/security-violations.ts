import { AlimError } from "@/lib/errors/errors";

export class ActivationCodeReusedAsSecret extends AlimError {
  constructor() {
    super(
      "SECURITY VIOLATION: You are attempting to use this device's activation code as its secret.",
      "03-001",
      403
    );
    this.name = "ActivationCodeReusedAsSecret";
  }
}
