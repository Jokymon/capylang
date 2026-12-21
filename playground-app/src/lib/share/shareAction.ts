import { copyText } from "../ui/clipboard";
import { encodeShareUrl } from "./shareHash";

export type ShareActionResult = {
  label: string;
  url: string;
  overSoftLimit: boolean;
  copied: boolean;
};

/** Encode source into the URL hash and copy the full link. */
export async function shareSourceLink(source: string): Promise<ShareActionResult> {
  const base = `${window.location.origin}${window.location.pathname}${window.location.search}`;
  const encoded = await encodeShareUrl(source, base);
  const url = `${base.replace(/#.*$/, "")}${encoded.hash}`;
  history.replaceState(null, "", encoded.hash);
  const copied = await copyText(url);

  let label: string;
  if (copied) {
    label = encoded.overSoftLimit ? "Copied (long URL)" : "Copied!";
  } else {
    label = encoded.overSoftLimit ? "URL set (long)" : "URL updated";
  }

  return {
    label,
    url,
    overSoftLimit: encoded.overSoftLimit,
    copied,
  };
}
